import { test } from 'node:test';
import assert from 'node:assert/strict';
import { errorText, fromReview, change, TITLE } from './claude-status.mjs';

test('kvotefeil gir nede, et svar gir oppe, og andre feil sier ingenting', () => {
  assert.equal(fromReview('', 'Claude AI usage limit reached'), 'nede');
  assert.equal(fromReview('request_changes', ''), 'oppe');
  assert.equal(fromReview('', 'Process exited with code 1'), null);
});

test('leser bare kjøringens egne feil, ikke koden som ble sett over', () => {
  const log = JSON.stringify([
    { type: 'user', message: { content: [{ text: 'diff: usage limit' }] } },
    { type: 'result', subtype: 'error_max_turns' },
  ]);
  assert.equal(fromReview('', errorText(log)), null);
  assert.equal(fromReview('', errorText(JSON.stringify([{ type: 'result', result: 'usage limit reached' }]))), 'nede');
  assert.equal(errorText('ikke json'), '');
});

test('endrer tittelen bare når tilstanden er ny', () => {
  assert.equal(change(TITLE.oppe, 'oppe'), null);
  assert.equal(change(TITLE.oppe, 'nede'), TITLE.nede);
  assert.equal(change(TITLE.oppe, null), null);
});
