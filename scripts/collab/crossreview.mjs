// Regelen for kryssreview og merging mellom Claude og Codex (docs/COLLAB.md, punkt 5 og 6).
// decide() er en ren funksjon og testes i crossreview.test.mjs. Resten snakker med GitHub.

import { execFileSync } from 'node:child_process';
import { pathToFileURL } from 'node:url';

export const SMALL = { lines: 200, files: 8 };
export const REPO_CHECK = 'Repo og regler';
export const CLAUDE_CHECK = 'Claude review';
export const UNREAL_STATUS = 'Unreal (PC)';
// Det faste kvote-issuet. Merkelappen «stopp» der betyr at Mathias har sagt stopp.
export const STATUS_ISSUE = 2;
export const STATUS_LABEL = 'claude-status';
// Kvote og køen til Codex skal alltid stå åpne.
export const FIXED_ISSUES = [STATUS_ISSUE, 3];

const CODEX = ['chatgpt-codex-connector[bot]', 'chatgpt-codex-connector'];
// Repoet er offentlig: linjen «Codex review: …» teller bare fra kontoene i avtalen.
const ACCOUNTS = ['matfelhau', ...CODEX];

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

// En godkjenning må høre til akkurat denne commiten. En review har commiten med seg, en vanlig kommentar
// må nevne hele SHA-en. Codex sin egen automatikk kan forkorte den.
function boundTo(it, sha, codex) {
  if (it.kind === 'review') return it.commit === sha;
  const named = String(it.body || '').match(/\b[0-9a-f]{10,40}\b/g) || [];
  return named.some((x) => x === sha || (codex && sha.startsWith(x)));
}

// Nyeste svar fra Codex på siste commit, eller null. Reaksjoner teller ikke, for de sier ikke hvilken commit de gjelder.
export function codexVerdict(items, headAt, headSha) {
  const found = [];
  for (const it of items) {
    const login = String(it.login || '').toLowerCase();
    if (!ACCOUNTS.includes(login)) continue;
    const codex = CODEX.includes(login);
    const explicit = marker(it.body);
    let v = explicit;
    if (!v && codex) {
      if (it.state === 'APPROVED' || CLEAN.test(it.body || '')) v = 'approve';
      else if (it.state === 'CHANGES_REQUESTED' || (it.kind === 'review' && it.body)) v = 'request_changes';
    }
    if (!v) continue;
    const at = Date.parse(it.at);
    // Et ønske om endringer i en kommentar uten SHA teller også, når det kom etter siste push.
    const counts = boundTo(it, headSha, codex) || (v === 'request_changes' && it.kind !== 'review' && at >= Date.parse(headAt));
    if (counts) found.push({ v, at, explicit: Boolean(explicit) });
  }
  found.sort((a, b) => a.at - b.at);
  // Et uklart «fant ingenting» kan ikke oppheve et tydelig ønske om endringer.
  const said = found.filter((x) => x.explicit).at(-1);
  if (said?.v === 'request_changes') return 'request_changes';
  return found.at(-1)?.v ?? null;
}

// Issuene PR-en lukker. GitHub lukker dem ikke selv når det er denne jobben som merger.
// Bare en hel linje «Closes #nr» teller, ikke sitater, kode, skjulte kommentarer eller omtale i løpende tekst.
export function closes(body) {
  const text = String(body || '')
    .replace(/<!--[\s\S]*?(-->|$)/g, '')
    .replace(/^ {0,3}(`{3,}|~{3,})[\s\S]*?(^ {0,3}\1[`~]*[ \t]*\r?$|(?![\s\S]))/gm, '');
  const found = text.matchAll(/^ {0,3}closes:? #(\d+)\.?[ \t]*\r?$/gim);
  return [...new Set([...found].map((m) => Number(m[1])))].filter((n) => !FIXED_ISSUES.includes(n));
}

// Sier om det er lov å merge nå. Kan ikke tilstanden bekreftes, er svaret nei.
export function stopReason(issue) {
  const labels = issue?.labels?.map((l) => l.name);
  if (issue?.state !== 'open' || !labels?.includes(STATUS_LABEL)) return 'kvote-issuet kan ikke bekreftes';
  return labels.includes('stopp') ? 'Mathias har sagt stopp' : null;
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
  if (labels.includes('blocked')) return wait('blocked');
  if (verdict === 'request_changes') return wait('Codex ba om endringer');
  if (verdict === 'approve') return merge('Codex godkjente');
  if (!claude) return merge('Claude godkjente');
  if (small) return merge('liten PR, Codex ser over etterpå', { postReview: true });
  return wait('venter på Codex', { askCodex });
}

// ---- GitHub ----

const R = `repos/${process.env.GITHUB_REPOSITORY}`;
const api = (...args) => JSON.parse(execFileSync('gh', ['api', ...args], { encoding: 'utf8', maxBuffer: 64 << 20 }) || 'null');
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
      ...pages(`${R}/pulls/${n}/reviews`).map((r) => ({ kind: 'review', login: r.user?.login, state: r.state, body: r.body, at: r.submitted_at, commit: r.commit_id })),
      ...pages(`${R}/issues/${n}/comments`).map((c) => ({ kind: 'comment', login: c.user?.login, body: c.body, at: c.created_at })),
    ],
  };
}

const github = {
  list: () => pages(`${R}/pulls?state=open`).map((p) => p.number),
  gather,
  status: () => api(`${R}/issues/${STATUS_ISSUE}`),
  issue: (n) => api(`${R}/issues/${n}`),
  close: (n) => api('-X', 'PATCH', `${R}/issues/${n}`, '-f', 'state=closed', '-f', 'state_reason=completed'),
  label: (n, name) => api(`${R}/issues/${n}/labels`, '-f', `labels[]=${name}`),
  basedOn: (branch) => pages(`${R}/pulls?state=open&base=${encodeURIComponent(branch)}`).map((p) => p.number),
  deleteBranch: (branch) => execFileSync('gh', ['api', '-X', 'DELETE', `${R}/git/refs/heads/${branch}`]),
  merge: (n, sha) => execFileSync('gh', ['pr', 'merge', String(n), '-R', process.env.GITHUB_REPOSITORY, '--squash', '--match-head-commit', sha], { stdio: 'inherit' }),
};

// Går gjennom alle åpne PR-er. Returnerer false hvis noe feilet.
export function run(gh, log = console.log) {
  let ok = true;
  for (const n of gh.list()) {
    try {
      const input = gh.gather(n);
      const d = decide(input);
      log(`#${n}: ${d.action} (${d.reason})`);
      if (d.askCodex && !input.labels.includes('needs-review')) gh.label(n, 'needs-review');
      if (d.action !== 'merge') continue;
      if (d.postReview) gh.label(n, 'codex-postreview');
      // Leses på nytt rett før hver merge, så stopp også gjelder midt i en kjøring.
      const stop = stopReason(gh.status());
      if (stop) { log(`#${n}: merges ikke, ${stop}`); continue; }
      gh.merge(n, input.pr.head.sha);
      for (const issue of closes(input.pr.body)) {
        const { state, pull_request: isPr } = gh.issue(issue);
        if (state === 'open' && !isPr) gh.close(issue);
      }
      // GitHub lukker PR-er som bygger på en gren når den slettes, så da beholdes grenen.
      const children = gh.basedOn(input.pr.head.ref);
      if (children.length) log(`#${n}: beholder grenen, for #${children.join(', #')} bygger på den`);
      else gh.deleteBranch(input.pr.head.ref);
    } catch (e) {
      ok = false;
      log(`::error::#${n}: ${e.message}`);
    }
  }
  return ok;
}

if (import.meta.url === pathToFileURL(process.argv[1] || '').href && !run(github)) process.exitCode = 1;
