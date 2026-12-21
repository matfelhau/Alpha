// Regelen for kryssreview og merging mellom Claude og Codex (docs/COLLAB.md, punkt 5 og 6).
// decide() er en ren funksjon og testes i crossreview.test.mjs. Resten snakker med GitHub.

import { execFileSync } from 'node:child_process';
import { pathToFileURL } from 'node:url';

export const SMALL = { lines: 200, files: 8 };
export const REPO_CHECK = 'Repo og regler';
export const CLAUDE_CHECK = 'Claude review';
export const UNREAL_STATUS = 'Unreal (PC)';
export const STATUS_LABEL = 'claude-status';

const CODEX = ['chatgpt-codex-connector[bot]', 'chatgpt-codex-connector'];
// Repoet er offentlig: linjen «Codex review: …» teller bare fra noen med tilgang til repoet.
const TRUSTED = ['OWNER', 'MEMBER', 'COLLABORATOR'];

// Endringer her kan endre selve reglene, så de merges aldri automatisk.
const BY_HAND = [/^\.github\//, /^scripts\/collab\//];
// Venter alltid på godkjenning, også når PR-en er liten: avtalen og lagrede data.
const NEVER_SMALL = [/^AGENTS\.md$/, /^CLAUDE\.md$/, /^docs\/COLLAB\.md$/, /^scripts\/pc\//, /save(game|data|d)|lagring|lagret/i];
const UNREAL = [/^(Source|Config|Content|Plugins)\//, /\.uproject$/];
const any = (list, files) => files.some((f) => list.some((re) => re.test(f)));

export const needsUnreal = (files) => any(UNREAL, files);
export const isSmall = (pr, files) =>
  (pr.additions || 0) + (pr.deletions || 0) <= SMALL.lines && files.length <= SMALL.files && !any(NEVER_SMALL, files);

export function marker(body) {
  const m = /^\s*\**codex review:?\**\s*:?\s*\**(approved?|request[ _-]?changes|changes requested)\b/im.exec(String(body || ''));
  if (!m) return null;
  return /^approve/i.test(m[1]) ? 'approve' : 'request_changes';
}

// Slik skriver Codex' automatiske review at den ikke fant noe.
const CLEAN = /didn[’']?t find any (major )?issues|no (major )?issues found/i;

// Nyeste svar fra Codex på siste commit, eller null.
export function codexVerdict(items, headAt, headSha) {
  let best = null;
  for (const it of items) {
    const at = Date.parse(it.at);
    if (!(at >= Date.parse(headAt))) continue;
    if (it.commit && it.commit !== headSha) continue;
    const codex = CODEX.includes(String(it.login || '').toLowerCase());
    if (!codex && !TRUSTED.includes(it.association)) continue;
    let v = marker(it.body);
    if (!v && codex) {
      if (it.kind === 'reaction') v = it.content === '+1' ? 'approve' : null;
      else if (it.state === 'APPROVED') v = 'approve';
      else if (it.state === 'CHANGES_REQUESTED') v = 'request_changes';
      else if (CLEAN.test(it.body || '')) v = 'approve';
      else if (it.kind === 'review' && it.body) v = 'request_changes';
    }
    if (v && (!best || at >= best.at)) best = { v, at };
  }
  return best && best.v;
}

// Siste kjøring av en sjekk: 'success' | 'failure' | 'pending'.
export function checkState(runs, name) {
  const last = runs.filter((r) => r.name === name).sort((a, b) => b.id - a.id)[0];
  if (!last || last.status !== 'completed') return 'pending';
  return last.conclusion === 'success' ? 'success' : 'failure';
}

export function statusState(statuses, name) {
  const s = statuses.find((x) => x.context === name);
  if (!s || s.state === 'pending') return 'pending';
  return s.state === 'success' ? 'success' : 'failure';
}

// { action: 'merge' | 'wait' | 'skip', reason, askCodex?, postReview? }
export function decide({ pr, repo, labels, files, runs, statuses, items, headAt }) {
  const skip = (reason) => ({ action: 'skip', reason });
  const wait = (reason, extra) => ({ action: 'wait', reason, ...extra });
  const merge = (reason, extra) => ({ action: 'merge', reason, ...extra });

  if (pr.head.repo?.full_name !== repo) return skip('kommer fra en kopi av repoet');
  const claude = pr.head.ref.startsWith('claude/');
  if (!claude && !pr.head.ref.startsWith('codex/')) return skip('ikke en claude/- eller codex/-gren');
  if (pr.base.ref !== 'main') return skip('går ikke til main');
  if (pr.draft) return skip('utkast');
  if (labels.includes('hold')) return skip('hold');

  const verdict = claude ? codexVerdict(items, headAt, pr.head.sha) : null;
  const small = isSmall(pr, files) && !any(BY_HAND, files);
  const askCodex = claude && !small && !verdict;

  const checks = [[REPO_CHECK, checkState(runs, REPO_CHECK)]];
  if (!claude) checks.push([CLAUDE_CHECK, checkState(runs, CLAUDE_CHECK)]);
  if (needsUnreal(files)) checks.push([UNREAL_STATUS, statusState(statuses, UNREAL_STATUS)]);
  const notGreen = checks.filter(([, s]) => s !== 'success').map(([n, s]) => `${n}: ${s}`);
  if (notGreen.length) return wait(notGreen.join(', '), { askCodex });

  if (pr.mergeable_state === 'dirty') return wait('konflikt med main', { askCodex });
  if (any(BY_HAND, files)) return wait('endrer reglene for merging, merges for hånd etter godkjenning', { askCodex });
  if (verdict === 'request_changes') return wait('Codex ba om endringer');
  if (verdict === 'approve') return merge('Codex godkjente');
  if (labels.includes('blocked')) return wait('blocked');
  if (!claude) return merge('Claude godkjente');
  if (small) return merge('liten PR, Codex ser over etterpå', { postReview: true });
  return wait('venter på Codex', { askCodex });
}

// ---- GitHub ----

const R = `repos/${process.env.GITHUB_REPOSITORY}`;
const api = (path, ...args) => JSON.parse(execFileSync('gh', ['api', path, ...args], { encoding: 'utf8', maxBuffer: 64 << 20 }) || 'null');
function pages(path) {
  const out = [];
  for (let p = 1; p < 30; p++) {
    const page = api(`${path}${path.includes('?') ? '&' : '?'}per_page=100&page=${p}`);
    const list = Array.isArray(page) ? page : page.check_runs || page.statuses || [];
    out.push(...list);
    if (list.length < 100) break;
  }
  return out;
}

function gather(n) {
  const pr = api(`${R}/pulls/${n}`);
  const sha = pr.head.sha;
  const runs = pages(`${R}/commits/${sha}/check-runs`);
  // Første sjekk på commiten viser når den kom til GitHub. Datoen i selve commiten kan være eldre.
  const starts = runs.map((r) => Date.parse(r.started_at)).filter((t) => t > 0);
  const headAt = starts.length ? new Date(Math.min(...starts)).toISOString() : new Date().toISOString();
  return {
    pr, runs, headAt,
    repo: process.env.GITHUB_REPOSITORY,
    labels: pr.labels.map((l) => l.name),
    // Et flyttet navn teller også: ellers kunne en regelfil flyttes bort uten godkjenning.
    files: pages(`${R}/pulls/${n}/files`).flatMap((f) => [f.filename, f.previous_filename].filter(Boolean)),
    statuses: pages(`${R}/commits/${sha}/status`),
    items: [
      ...pages(`${R}/pulls/${n}/reviews`).map((r) => ({ kind: 'review', login: r.user?.login, association: r.author_association, state: r.state, body: r.body, at: r.submitted_at, commit: r.commit_id })),
      ...pages(`${R}/issues/${n}/comments`).map((c) => ({ kind: 'comment', login: c.user?.login, association: c.author_association, body: c.body, at: c.created_at })),
      ...pages(`${R}/issues/${n}/reactions`).map((x) => ({ kind: 'reaction', login: x.user?.login, content: x.content, at: x.created_at })),
    ],
  };
}

function act(n, input, d) {
  console.log(`#${n}: ${d.action} (${d.reason})`);
  const label = (name) => input.labels.includes(name) || api(`${R}/issues/${n}/labels`, '-f', `labels[]=${name}`);
  if (d.askCodex) label('needs-review');
  if (d.action !== 'merge') return;
  if (d.postReview) label('codex-postreview');
  execFileSync('gh', ['pr', 'merge', String(n), '-R', process.env.GITHUB_REPOSITORY, '--squash', '--delete-branch', '--match-head-commit', input.pr.head.sha], { stdio: 'inherit' });
}

function main() {
  const status = api(`${R}/issues?state=open&labels=${STATUS_LABEL}`)[0];
  if (status?.labels.some((l) => l.name === 'stopp')) return console.log('Mathias har sagt stopp. Ingenting merges.');
  let failed = false;
  for (const { number } of pages(`${R}/pulls?state=open`)) {
    try {
      const input = gather(number);
      act(number, input, decide(input));
    } catch (e) {
      failed = true;
      console.log(`::error::#${number}: ${e.message}`);
    }
  }
  if (failed) process.exitCode = 1;
}

if (import.meta.url === pathToFileURL(process.argv[1] || '').href) main();
