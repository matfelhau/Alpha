// Kjører PC-skriptet mot en etterligning av Unreal og gh, og ser hva det melder til GitHub.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { mkdtempSync, mkdirSync, writeFileSync, copyFileSync, readFileSync, existsSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, dirname, delimiter } from 'node:path';

const PWSH = process.env.PWSH || 'pwsh';
const missing = process.platform === 'win32' || spawnSync(PWSH, ['-v']).error;
const skip = missing && !process.env.CI ? 'trenger pwsh på Linux eller Mac' : false;

const OK = 'Test Completed. Result={Success} Name={a}\n';
const FAIL = 'Test Completed. Result={Fail} Name={b}\n';
const END = '**** TEST COMPLETE. EXIT CODE: 0 ****\n';

function sjekk({ log = '', build = 0, args = [], dirty = false, nekt = false }) {
  const dir = mkdtempSync(join(tmpdir(), 'unreal-sjekk-'));
  const file = (path, body, mode) => { mkdirSync(dirname(join(dir, path)), { recursive: true }); writeFileSync(join(dir, path), body, { mode }); };
  file('ue/Engine/Build/BatchFiles/Build.bat', `#!/bin/bash\nexit ${build}\n`, 0o755);
  file('ue/Engine/Binaries/Win64/UnrealEditor-Cmd.exe', '#!/bin/bash\nfor a in "$@"; do case "$a" in -abslog=*) l="${a#-abslog=}"; l="${l//\\\\//}";; esac; done\nmkdir -p "$(dirname "$l")"; printf %s "$LOGG" > "$l"\n', 0o755);
  file('bin/gh', '#!/bin/bash\nif [ "$1" = repo ]; then echo o/r; else echo "$*" >> "$KALL"; [ -z "$NEKT" ]; fi\n', 0o755);
  file('repo/Hordespill.uproject', '{"EngineAssociation":"5.9"}');
  file('repo/.gitignore', 'Saved/\n');
  mkdirSync(join(dir, 'repo/scripts/pc'), { recursive: true });
  copyFileSync(new URL('./unreal-sjekk.ps1', import.meta.url), join(dir, 'repo/scripts/pc/unreal-sjekk.ps1'));
  const git = (...a) => assert.equal(spawnSync('git', ['-C', join(dir, 'repo'), '-c', 'user.name=t', '-c', 'user.email=t@example.com', '-c', 'commit.gpgsign=false', ...a]).status, 0);
  git('init', '-q'); git('add', '-A'); git('commit', '-qm', 't');
  if (dirty) file('repo/ny.txt', 'x');
  const kall = join(dir, 'kall');
  const r = spawnSync(PWSH, ['-NoProfile', '-File', join(dir, 'repo/scripts/pc/unreal-sjekk.ps1'), ...args], {
    encoding: 'utf8', env: { ...process.env, UE_ROOT: join(dir, 'ue'), LOGG: log, KALL: kall, NEKT: nekt ? '1' : '', PATH: join(dir, 'bin') + delimiter + process.env.PATH },
  });
  const calls = existsSync(kall) ? readFileSync(kall, 'utf8') : '';
  if (nekt) return { ok: r.status === 0, text: r.stdout + r.stderr };
  return { ok: r.status === 0, states: [...calls.matchAll(/state=(\w+)/g)].map((m) => m[1]) };
}

test('alle tester grønne meldes som grønt', { skip }, () => {
  assert.deepEqual(sjekk({ log: 'LogX: Error: selvtest\n' + OK + OK + END }), { ok: true, states: ['pending', 'success'] });
});

test('feil, ingen tester, avbrutt kjøring og feilet bygg meldes som rødt', { skip }, () => {
  for (const c of [{ log: OK + FAIL + END }, { log: END }, { log: OK }, { build: 6 }]) {
    assert.deepEqual(sjekk(c), { ok: false, states: ['pending', 'failure'] }, JSON.stringify(c));
  }
});

test('et utvalg av testene kan aldri melde resultatet', { skip }, () => {
  const log = OK + END;
  assert.deepEqual(sjekk({ log, args: ['-Tester', 'Hordespill.Horde.'] }), { ok: false, states: [] });
  assert.deepEqual(sjekk({ log, args: ['-Tester', 'Hordespill.Horde.', '-IkkeMeld'] }), { ok: true, states: [] });
});

test('endringer som ikke er commitet, kan ikke melde resultatet', { skip }, () => {
  assert.deepEqual(sjekk({ log: OK + END, dirty: true }), { ok: false, states: [] });
});

test('mangler nøkkelen tilgang, stopper sjekken før bygget og sier hva som er galt', { skip }, () => {
  const r = sjekk({ log: OK + END, nekt: true });
  assert.equal(r.ok, false);
  assert.match(r.text, /Commit statuses/);
});
