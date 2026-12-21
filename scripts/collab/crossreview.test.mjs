import { test } from 'node:test';
import assert from 'node:assert/strict';
import { decide, marker, codexVerdict, checkState, isSmall, needsUnreal } from './crossreview.mjs';

const REPO = 'matfelhau/Alpha';
const HEAD = '2026-12-22T10:00:00Z';
const later = (h) => new Date(Date.parse(HEAD) + h * 3600e3).toISOString();
const ok = (id, name) => ({ id, name, status: 'completed', conclusion: 'success' });
const input = ({ pr, ...over } = {}) => ({
  repo: REPO, labels: [], files: ['docs/planer/7-ildspor.md'], runs: [ok(1, 'Repo og regler')], statuses: [], items: [], headAt: HEAD,
  ...over,
  pr: { additions: 40, deletions: 10, draft: false, mergeable_state: 'clean', base: { ref: 'main' }, head: { ref: 'claude/x', sha: 'abc', repo: { full_name: REPO } }, ...pr },
});
const branch = (ref) => ({ head: { ref, sha: 'abc', repo: { full_name: REPO } } });
const line = (body, over) => ({ kind: 'comment', login: 'matfelhau', association: 'OWNER', body, at: later(1), ...over });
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
  assert.equal(decide(input({ pr: big, items: [line('Codex review: approve')] })).action, 'merge');
  assert.equal(decide(input({ pr: big, items: [line('Codex review: request changes')] })).action, 'wait');
});

test('ønske om endringer stopper også en liten PR, til det kommer en ny commit', () => {
  const items = [line('Codex review: request changes')];
  assert.equal(decide(input({ items })).action, 'wait');
  assert.equal(decide(input({ items, headAt: later(2) })).action, 'merge');
});

test('godkjenning gjelder bare siste commit', () => {
  assert.equal(codexVerdict([line('Codex review: approve', { at: later(-1) })], HEAD, 'abc'), null);
  assert.equal(codexVerdict([line('Codex review: approve', { kind: 'review', commit: 'gammel' })], HEAD, 'abc'), null);
  assert.equal(codexVerdict([line('Codex review: approve', { kind: 'review', commit: 'abc' })], HEAD, 'abc'), 'approve');
});

test('fremmede kan ikke godkjenne i det offentlige repoet', () => {
  for (const association of ['NONE', 'CONTRIBUTOR', undefined]) {
    assert.equal(codexVerdict([line('Codex review: approve', { login: 'fremmed', association })], HEAD, 'abc'), null);
  }
});

test('nyeste svar vinner, og Codex sin automatiske review forstås', () => {
  const bot = { login: 'chatgpt-codex-connector[bot]', association: 'NONE' };
  assert.equal(codexVerdict([line('Codex review: request changes'), line('Codex review: approve', { at: later(2) })], HEAD, 'abc'), 'approve');
  assert.equal(codexVerdict([line("Codex Review: Didn't find any major issues.", bot)], HEAD, 'abc'), 'approve');
  assert.equal(codexVerdict([line('Here are some suggestions', { ...bot, kind: 'review', state: 'COMMENTED' })], HEAD, 'abc'), 'request_changes');
  assert.equal(codexVerdict([line('', { ...bot, kind: 'reaction', content: '+1' })], HEAD, 'abc'), 'approve');
  assert.equal(codexVerdict([line('', { ...bot, kind: 'reaction', content: 'eyes' })], HEAD, 'abc'), null);
});

test('Codex-PR trenger godkjent Claude review, uansett størrelse', () => {
  const pr = { ...big, ...branch('codex/x') };
  assert.equal(decide(input({ pr })).action, 'wait');
  assert.equal(decide(input({ pr, runs: [ok(1, 'Repo og regler'), ok(2, 'Claude review')] })).action, 'merge');
  assert.equal(decide(input({ pr, items: [line('Codex review: approve')] })).action, 'wait');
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
    assert.equal(decide(input({ files: [f], items: [line('Codex review: approve')] })).action, 'wait');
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
  const approve = [line('Codex review: approve')];
  assert.equal(decide(input({ labels: ['hold'], items: approve })).action, 'skip');
  assert.equal(decide(input({ labels: ['blocked'] })).action, 'wait');
  assert.equal(decide(input({ pr: { draft: true } })).action, 'skip');
  assert.equal(decide(input({ pr: { mergeable_state: 'dirty' }, items: approve })).action, 'wait');
  assert.equal(decide(input({ pr: branch('annet/x') })).action, 'skip');
  assert.equal(decide(input({ pr: { base: { ref: 'claude/y' } } })).action, 'skip');
  assert.equal(decide(input({ pr: { head: { ref: 'claude/x', sha: 'abc', repo: { full_name: 'fremmed/Alpha' } } } })).action, 'skip');
  assert.equal(decide(input({ pr: { head: { ref: 'claude/x', sha: 'abc', repo: null } } })).action, 'skip');
});
