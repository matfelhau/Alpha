// Viser Codex om Claude er oppe eller tom for kvote (docs/COLLAB.md, punkt 8).
// Tilstanden står i tittelen på det åpne issuet med merkelappen claude-status.
//
//   node scripts/collab/claude-status.mjs ci <loggfil> <svar>        fra Claude review i pr.yml
//   node scripts/collab/claude-status.mjs sett oppe|nede "<grunn>"   for hånd

import { execFileSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';

export const TITLE = { oppe: 'Kvote: Claude er 🟢 oppe', nede: 'Kvote: Claude er 🔴 nede' };
const QUOTA = /usage limit|limit reached|rate[ _-]?limit|credit balance|out of (credits|quota)|quota exceeded|\b429\b/i;

// Bare kjøringens egne feil og resultat. Diffen som ble lest, kan selv inneholde ordet «usage limit».
export function errorText(raw) {
  let data;
  try { data = JSON.parse(raw); } catch { return ''; }
  return [data].flat()
    .filter((m) => m && (m.type === 'result' || m.type === 'error' || m.is_error))
    .map((m) => [m.subtype, m.error, m.result, m.message?.content?.[0]?.text].filter((x) => typeof x === 'string').join(' '))
    .join('\n');
}

// En vanlig feil sier ingenting om kvoten, og gir null.
export function fromReview(verdict, log) {
  if (verdict === 'approve' || verdict === 'request_changes') return 'oppe';
  return QUOTA.test(log || '') ? 'nede' : null;
}

export const change = (title, next) => (next && title !== TITLE[next] ? TITLE[next] : null);

function apply(next, reason) {
  const api = (...args) => JSON.parse(execFileSync('gh', ['api', ...args], { encoding: 'utf8' }) || 'null');
  const R = `repos/${process.env.GITHUB_REPOSITORY || 'matfelhau/Alpha'}`;
  const issue = api(`${R}/issues?state=open&labels=claude-status`)[0];
  if (!issue) throw new Error('Fant ikke issuet med merkelappen claude-status');
  const title = change(issue.title, next);
  if (!title) return console.log(`Uendret: ${issue.title}`);
  api('-X', 'PATCH', `${R}/issues/${issue.number}`, '-f', `title=${title}`);
  const what = next === 'nede'
    ? 'Codex: ta over etter docs/COLLAB.md, punkt 8, med mindre issuet har merkelappen `stopp`.'
    : 'Codex: gi tilbake det du ikke har begynt på, og kjør mislykkede Claude-reviewer på nytt, én om gangen.';
  api(`${R}/issues/${issue.number}/comments`, '-f', `body=**Claude er ${next}.** ${reason || ''}\n\n${what}`);
  console.log(title);
}

function main() {
  const [mode, a, b] = process.argv.slice(2);
  if (mode === 'ci') {
    let log = '';
    try { log = readFileSync(a, 'utf8'); } catch {}
    const next = fromReview(b, errorText(log));
    if (next) apply(next, next === 'nede' ? 'Reviewen i CI traff kvotegrensen.' : 'Reviewen i CI virker igjen.');
  } else if (mode === 'sett' && TITLE[a]) apply(a, b);
  else {
    console.log('Bruk: claude-status.mjs ci <loggfil> <svar> | sett oppe|nede "<grunn>"');
    process.exitCode = 1;
  }
}

if (import.meta.url === pathToFileURL(process.argv[1] || '').href) main();
