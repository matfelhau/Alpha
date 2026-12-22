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

function sjekk({ log = '', log2 = log, exit = 0, build = 0, args = [], dirty = false, nekt = false }) {
  const dir = mkdtempSync(join(tmpdir(), 'unreal-sjekk-'));
  const file = (path, body, mode) => { mkdirSync(dirname(join(dir, path)), { recursive: true }); writeFileSync(join(dir, path), body, { mode }); };
  file('ue/Engine/Build/BatchFiles/Build.bat', `#!/bin/bash\ncase " $* " in *" -NoHotReloadFromIDE "*) exit ${build};; esac\nexit 9\n`, 0o755);
  file('ue/Engine/Binaries/Win64/UnrealEditor-Cmd.exe', '#!/bin/bash\nfor a in "$@"; do case "$a" in -abslog=*) l="${a#-abslog=}"; l="${l//\\\\//}";; esac; done\nmkdir -p "$(dirname "$l")"; echo x >> "$KJORT"; [ "$(wc -l < "$KJORT")" -gt 1 ] && LOGG="$LOGG2"; printf %s "$LOGG" > "$l"; exit "$SLUTT"\n', 0o755);
  file('bin/gh', '#!/bin/bash\nif [ "$1" = repo ]; then echo o/r; else echo "$*" >> "$KALL"; [ -z "$NEKT" ]; fi\n', 0o755);
  file('repo/Hordespill.uproject', '{"EngineAssociation":"5.9"}');
  file('repo/.gitignore', 'Saved/\n');
  mkdirSync(join(dir, 'repo/scripts/pc'), { recursive: true });
  copyFileSync(new URL('./unreal-sjekk.ps1', import.meta.url), join(dir, 'repo/scripts/pc/unreal-sjekk.ps1'));
  const git = (...a) => assert.equal(spawnSync('git', ['-C', join(dir, 'repo'), '-c', 'user.name=t', '-c', 'user.email=t@example.com', '-c', 'commit.gpgsign=false', ...a]).status, 0);
  git('init', '-q'); git('add', '-A'); git('commit', '-qm', 't');
  if (dirty) file('repo/ny.txt', 'x');
  const kall = join(dir, 'kall');
  const kjort = join(dir, 'kjort');
  const r = spawnSync(PWSH, ['-NoProfile', '-File', join(dir, 'repo/scripts/pc/unreal-sjekk.ps1'), ...args], {
    encoding: 'utf8', env: { ...process.env, UE_ROOT: join(dir, 'ue'), LOGG: log, LOGG2: log2, SLUTT: String(exit), KJORT: kjort, KALL: kall, NEKT: nekt ? '1' : '', PATH: join(dir, 'bin') + delimiter + process.env.PATH },
  });
  const calls = existsSync(kall) ? readFileSync(kall, 'utf8') : '';
  if (nekt) return { ok: r.status === 0, text: r.stdout + r.stderr };
  if (exit || log2 !== log) return { ok: r.status === 0, runs: readFileSync(kjort, 'utf8').length / 2, last: calls.trim().split('\n').at(-1) };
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

test('mangler bare sluttlinjen, prøves testene én gang til, og det andre forsøket avgjør', { skip }, () => {
  const grønn = sjekk({ log: OK, log2: OK + OK + END });
  assert.deepEqual([grønn.ok, grønn.runs], [true, 2]);
  assert.match(grønn.last, /state=success .*2 tester er grønne på andre forsøk/);
  const rød = sjekk({ log: OK, log2: OK + FAIL + END });
  assert.deepEqual([rød.ok, rød.runs], [false, 2]);
  assert.match(rød.last, /state=failure/);
});

test('krasj og røde tester prøves ikke på nytt', { skip }, () => {
  for (const c of [{ log: OK, log2: OK + END, exit: 3 }, { log: OK + END, exit: 3 }, { log: OK + FAIL, log2: OK + END }]) {
    const r = sjekk(c);
    assert.deepEqual([r.ok, r.runs], [false, 1]);
    assert.match(r.last, /state=failure/);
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
