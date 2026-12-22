import { test } from 'node:test';
import assert from 'node:assert/strict';
import { decide, marker, codexVerdict, checkState, isSmall, needsUnreal, run, stopReason, closes } from './crossreview.mjs';

const REPO = 'matfelhau/Alpha';
const HEAD = '2026-12-22T10:00:00Z';
const SHA = 'b'.repeat(40);
const OLD = 'a'.repeat(40);
const YES = `Commit: ${SHA}\nCodex review: approve`;
const NO = 'Codex review: request changes';
const later = (h) => new Date(Date.parse(HEAD) + h * 3600e3).toISOString();
const ok = (id, name) => ({ id, name, status: 'completed', conclusion: 'success' });
const input = ({ pr, ...over } = {}) => ({
  repo: REPO, labels: [], files: ['docs/planer/7-ildspor.md'], runs: [ok(1, 'Repo og regler')], statuses: [], items: [], headAt: HEAD,
  ...over,
  pr: { additions: 40, deletions: 10, draft: false, mergeable_state: 'clean', base: { ref: 'main' }, head: { ref: 'claude/x', sha: SHA, repo: { full_name: REPO } }, ...pr },
});
const branch = (ref) => ({ head: { ref, sha: SHA, repo: { full_name: REPO } } });
const line = (body, over) => ({ kind: 'comment', login: 'matfelhau', body, at: later(1), ...over });
const big = { additions: 900 };

test('leser svarlinjen fra Codex', () => {
  assert.equal(marker('Codex review: approve'), 'approve');
  assert.equal(marker('**Codex review: request changes**\nfunn'), 'request_changes');
  assert.equal(marker('> sitat\nCodex review: approved'), 'approve');
  assert.equal(marker('Venter på Codex review: approve'), null);
  assert.equal(marker(undefined), null);
});

test('liten Claude-PR merges når alt er grønt, og Codex ser over etterpå', () => {
  const d = decide(input());
  assert.equal(d.action, 'merge');
  assert.equal(d.postReview, true);
});

test('stor Claude-PR venter på Codex', () => {
  const d = decide(input({ pr: big }));
  assert.equal(d.action, 'wait');
  assert.equal(d.askCodex, true);
  assert.equal(decide(input({ pr: big, items: [line(YES)] })).action, 'merge');
  assert.equal(decide(input({ pr: big, items: [line(NO)] })).action, 'wait');
});

test('ønske om endringer stopper også en liten PR, til det kommer en ny commit', () => {
  const items = [line(NO)];
  assert.equal(decide(input({ items })).action, 'wait');
  assert.equal(decide(input({ items, headAt: later(2) })).action, 'merge');
});

test('godkjenning av A teller ikke for B, selv om den kommer etter at B er pushet', () => {
  assert.equal(codexVerdict([line(`Commit: ${OLD}\nCodex review: approve`)], HEAD, SHA), null);
  assert.equal(codexVerdict([line('Codex review: approve')], HEAD, SHA), null);
  assert.equal(codexVerdict([line(`Commit: ${SHA.slice(0, 12)}\nCodex review: approve`)], HEAD, SHA), null);
  assert.equal(codexVerdict([line(YES)], HEAD, SHA), 'approve');
  assert.equal(codexVerdict([line('Codex review: approve', { kind: 'review', commit: OLD })], HEAD, SHA), null);
  assert.equal(codexVerdict([line('Codex review: approve', { kind: 'review', commit: SHA })], HEAD, SHA), 'approve');
});

test('bare kontoene i avtalen kan godkjenne, heller ikke andre samarbeidspartnere', () => {
  for (const association of ['NONE', 'CONTRIBUTOR', 'MEMBER', 'COLLABORATOR']) {
    assert.equal(codexVerdict([line(YES, { login: 'annen', association })], HEAD, SHA), null);
  }
  assert.equal(codexVerdict([line(YES, { login: 'github-actions[bot]' })], HEAD, SHA), null);
});

test('nyeste tydelige svar vinner, og Codex sin automatiske review forstås', () => {
  const bot = { login: 'chatgpt-codex-connector[bot]' };
  const clean = line(`Codex Review: Didn't find any major issues. Reviewed commit: ${SHA.slice(0, 10)}`, { ...bot, at: later(3) });
  assert.equal(codexVerdict([line(NO), line(YES, { at: later(2) })], HEAD, SHA), 'approve');
  assert.equal(codexVerdict([clean], HEAD, SHA), 'approve');
  assert.equal(codexVerdict([line(NO), clean], HEAD, SHA), 'request_changes');
  assert.equal(codexVerdict([line('Here are some suggestions', { ...bot, kind: 'review', state: 'COMMENTED', commit: SHA })], HEAD, SHA), 'request_changes');
  assert.equal(codexVerdict([line('', { ...bot, kind: 'reaction', content: '+1' })], HEAD, SHA), null);
});

test('stopp og ukjent status hindrer merging', () => {
  const issue = (state, ...names) => ({ state, labels: names.map((name) => ({ name })) });
  assert.equal(stopReason(issue('open', 'claude-status')), null);
  assert.match(stopReason(issue('open', 'claude-status', 'stopp')), /stopp/);
  for (const x of [undefined, null, {}, issue('closed', 'claude-status'), issue('open')]) assert.match(stopReason(x), /bekreftes/);
});

test('stopp mellom to PR-er gjelder med en gang, og status som ikke kan leses gir ingen merge', () => {
  const up = { state: 'open', labels: [{ name: 'claude-status' }] };
  const fake = (statuses) => {
    const merged = [];
    const ok = run({
      list: () => [1, 2], gather: () => input(), label: () => {},
      status: () => { const s = statuses.shift(); if (s instanceof Error) throw s; return s; },
      merge: (n) => merged.push(n), close: () => {}, basedOn: () => [], deleteBranch: () => {},
    }, () => {});
    return { merged, ok };
  };
  assert.deepEqual(fake([up, up]), { merged: [1, 2], ok: true });
  assert.deepEqual(fake([up, { ...up, labels: [...up.labels, { name: 'stopp' }] }]), { merged: [1], ok: true });
  assert.deepEqual(fake([new Error('nede'), null]), { merged: [], ok: false });
});

test('Codex-PR trenger godkjent Claude review, uansett størrelse', () => {
  const pr = { ...big, ...branch('codex/x') };
  assert.equal(decide(input({ pr })).action, 'wait');
  assert.equal(decide(input({ pr, runs: [ok(1, 'Repo og regler'), ok(2, 'Claude review')] })).action, 'merge');
  assert.equal(decide(input({ pr, items: [line(YES)] })).action, 'wait');
});

test('spillkode trenger grønt bygg og grønne tester fra PC-en', () => {
  const files = ['Source/Hordespill/Horde.cpp'];
  assert.equal(needsUnreal(files), true);
  assert.equal(needsUnreal(['Hordespill.uproject']), true);
  assert.equal(needsUnreal(['docs/COLLAB.md']), false);
  assert.equal(decide(input({ files })).action, 'wait');
  assert.equal(decide(input({ files, statuses: [{ context: 'Unreal (PC)', state: 'failure' }] })).action, 'wait');
  assert.equal(decide(input({ files, statuses: [{ context: 'Unreal (PC)', state: 'success' }] })).action, 'merge');
});

test('røde eller manglende sjekker venter, og en ny kjøring erstatter den gamle', () => {
  const fail = { id: 1, name: 'x', status: 'completed', conclusion: 'failure' };
  assert.equal(decide(input({ runs: [] })).action, 'wait');
  assert.equal(checkState([fail], 'x'), 'failure');
  assert.equal(checkState([ok(2, 'x'), fail], 'x'), 'success');
  assert.equal(checkState([ok(1, 'x'), { id: 2, name: 'x', status: 'in_progress' }], 'x'), 'pending');
});

test('endringer i reglene merges aldri automatisk, heller ikke etter godkjenning', () => {
  for (const f of ['.github/workflows/pr.yml', 'scripts/collab/crossreview.mjs']) {
    const d = decide(input({ files: [f] }));
    assert.equal(d.action, 'wait');
    assert.equal(d.askCodex, true);
    assert.equal(decide(input({ files: [f], items: [line(YES)] })).action, 'wait');
  }
});

test('avtalen og lagrede data regnes aldri som en liten PR', () => {
  const pr = { additions: 1, deletions: 0 };
  for (const f of ['AGENTS.md', 'docs/COLLAB.md', 'Source/Hordespill/HordeSaveGame.cpp']) assert.equal(isSmall(pr, [f]), false, f);
  assert.equal(isSmall(pr, ['Source/Hordespill/Horde.cpp']), true);
  assert.equal(isSmall({ additions: 201 }, ['a.cpp']), false);
  assert.equal(isSmall(pr, Array(9).fill('a.cpp')), false);
});

test('hold, blocked, utkast, konflikt, kopier og andre grener merges ikke', () => {
  const approve = [line(YES)];
  assert.equal(decide(input({ labels: ['hold'], items: approve })).action, 'skip');
  assert.equal(decide(input({ labels: ['blocked'] })).action, 'wait');
  assert.equal(decide(input({ pr: big, labels: ['blocked'], items: approve })).action, 'wait');
  assert.equal(decide(input({ pr: { draft: true } })).action, 'skip');
  assert.equal(decide(input({ pr: { mergeable_state: 'dirty' }, items: approve })).action, 'wait');
  assert.equal(decide(input({ pr: branch('annet/x') })).action, 'skip');
  assert.equal(decide(input({ pr: { base: { ref: 'claude/y' } } })).action, 'skip');
  assert.equal(decide(input({ pr: { head: { ref: 'claude/x', sha: SHA, repo: { full_name: 'fremmed/Alpha' } } } })).action, 'skip');
  assert.equal(decide(input({ pr: { head: { ref: 'claude/x', sha: SHA, repo: null } } })).action, 'skip');
});

test('bare en egen linje «Closes #nr» lukker en oppgave', () => {
  const body = [
    '<!-- Closes #20 -->', 'Closes #14', 'Eksempel: `Closes #21`', '> Closes #22', '    Closes #23', '- Closes #24',
    '```', 'Closes #25', '```', '~~~~md', 'Closes #26', '~~~', 'Closes #27', '~~~~', 'Denne PR-en closes #28.', 'Closes #14', 'closes #7\r', '`Closes #29`',
  ].join('\n');
  assert.deepEqual(closes(body), [14, 7]);
  assert.deepEqual(closes('```\nCloses #5'), []);
  assert.deepEqual(closes('Closes #2\nCloses #3'), []);
  assert.deepEqual(closes(null), []);
});

test('etter en automatisk merge lukkes bare den tiltenkte, åpne oppgaven', () => {
  const issues = { 14: { state: 'open' }, 15: { state: 'open', pull_request: {} }, 16: { state: 'closed' }, 2: { state: 'open' } };
  const kjør = (merge) => {
    const closed = [];
    const ok = run({
      list: () => [1], gather: () => input({ pr: { body: 'Closes #14\nCloses #15\nCloses #16\nCloses #2\nEksempel: `Closes #3`' } }), label: () => {},
      status: () => ({ state: 'open', labels: [{ name: 'claude-status' }] }), issue: (n) => issues[n], merge, close: (n) => closed.push(n), basedOn: () => [], deleteBranch: () => {},
    }, () => {});
    return { ok, closed };
  };
  assert.deepEqual(kjør(() => {}), { ok: true, closed: [14] });
  assert.deepEqual(kjør(() => { throw new Error('nei'); }), { ok: false, closed: [] });
});

test('grenen slettes etter merge, men beholdes når en åpen PR bygger på den eller det ikke kan sjekkes', () => {
  const kjør = (basedOn, merge = () => {}) => {
    const deleted = [];
    const ok = run({
      list: () => [1], gather: () => input(), label: () => {}, merge, basedOn, deleteBranch: (b) => deleted.push(b),
      status: () => ({ state: 'open', labels: [{ name: 'claude-status' }] }),
    }, () => {});
    return { ok, deleted };
  };
  assert.deepEqual(kjør(() => []), { ok: true, deleted: ['claude/x'] });
  assert.deepEqual(kjør((b) => (b === 'claude/x' ? [19] : [])), { ok: true, deleted: [] });
  assert.deepEqual(kjør(() => { throw new Error('nede'); }), { ok: false, deleted: [] });
  assert.deepEqual(kjør(() => [], () => { throw new Error('nei'); }), { ok: false, deleted: [] });
});
