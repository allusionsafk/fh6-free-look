"""Runs the add-on inside the stand-in game with a real ReShade. usage: python run.py <dxgi.dll of ReShade with add-on support> [modes...]"""
import os, shutil, subprocess, sys, tempfile, concurrent.futures as cf
here = os.path.dirname(os.path.abspath(__file__)); root = os.path.dirname(here)
def run(mode):
    d = tempfile.mkdtemp(prefix='freelook-'); shutil.copy(sys.argv[1], d + '/dxgi.dll'); shutil.copy(root + '/dist/FreeLook.addon64', d); shutil.copy(root + '/obj/fakegame.exe', d)
    [shutil.copy(x, d) for x in os.environ.get('ALSO', '').split(';') if x]
    open(d + '/ReShade.ini', 'w').write('[OVERLAY]\nTutorialProgress=4\n')
    env = dict(os.environ); mode != 'pad' and env.update(FREELOOK_TEST='1')
    if mode == 'pad': env['FREELOOK_TEST'] = '2'
    helper = subprocess.Popen(['pwsh', '-NoProfile', '-File', here + '/pad.ps1'], creationflags=0x08000000) if mode == 'pad' else None
    end = lambda *a: subprocess.run([d + '/fakegame.exe', *a], cwd=d, env=env, capture_output=True, timeout=60, creationflags=0x08000000).returncode
    left = lambda: ' '.join(sorted(f + '=' + open(d + '/' + f).read() for f in os.listdir(d) if f in ('FreeLook.busy', 'FreeLook.off')))
    if mode == 'blocked': [end('die') for _ in range(2)]; assert left() == 'FreeLook.busy=20', left()
    if mode == 'guard': # the game ends early in different ways; expected: exit code 9 = the add-on was on, 8 = it was off, then the files left
        out = ''; bad = 0
        def expect(what, code, files, *a):
            nonlocal out, bad; got = end(*a); ok = got == code and left() == files; bad += not ok; out += f"{'ok  ' if ok else 'FAIL'} {what}: exit {got}, files [{left()}]\n"
        expect('quit right after the start', 9, 'FreeLook.busy=10', 'die'); expect('the next start works and clears it, quit after R3', 9, 'FreeLook.busy=01', 'r3die'); expect('the next start works, R3 runs well', 9, '', 'well')
        expect('quit after R3', 9, 'FreeLook.busy=01', 'r3die'); expect('again after R3: that is two in a row', 9, 'FreeLook.busy=02', 'r3die'); expect('now it is off', 8, 'FreeLook.off=02', 'r3die'); expect('and stays off', 8, 'FreeLook.off=02', 'well')
        os.remove(d + '/FreeLook.off'); expect('Try again: on', 9, '', 'well'); open(d + '/FreeLook.busy', 'w').close(); expect('an empty file from 0.5.3: on', 9, '', 'well'); open(d + '/FreeLook.busy', 'w').write('x'); expect('a damaged file: on', 9, '', 'well')
        shutil.rmtree(d, True); return mode, bad, out, [], d
    r = subprocess.run([d + '/fakegame.exe', mode], cwd=d, env=env, capture_output=True, text=True, timeout=90, creationflags=0x08000000)
    helper and helper.wait(20)
    log = [l.split('|', 2)[-1].strip() for l in open(d + '/ReShade.log', encoding='utf-8', errors='replace') if 'Free Look' in l or 'rror' in l or '[' in l and 'FreeLook' in l] if os.path.exists(d + '/ReShade.log') else ['no log']
    files = [f for f in os.listdir(d) if f.startswith('FreeLook')]; log.append('files left: ' + ', '.join(files))
    return mode, r.returncode, r.stdout + r.stderr, log, d
with cf.ThreadPoolExecutor(5) as e:
    bad = 0
    for mode, code, out, log, d in e.map(run, sys.argv[2:] or ['drive', 'edges', 'feedback', 'lost', 'blocked', 'guard', 'pad']): print(f'== {mode} (exit {code})\n{out}' + '\n'.join('   log: ' + l[:170] for l in log)); bad |= code != 0; print('  ', d) if code else shutil.rmtree(d, True)
sys.exit(bad)
