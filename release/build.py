"""Build both Apple Silicon targets from the source tree root."""
from pathlib import Path
import concurrent.futures
import subprocess as sp
import tempfile

MODULES = dict(signal_decoder='signal-decoder', spectrum_tools='spectrum-tools',
               cw_reader='cw', sstv_rx='sstv', pocsag_rx='pocsag', ais_rx='ais',
               adsb_rx='adsb', acars_rx='acars', wefax_rx='wefax', wwv_rx='wwv')


def build(key):
    folder = Path(MODULES[key])
    flags = ['clang++', '-std=c++17', '-O2', '-w', '-mmacosx-version-min=15.0',
             '-ffile-prefix-map=' + str(Path.cwd()) + '=.']
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / 'test'
        sp.run(flags + ['test.cpp', '-o', exe], cwd=folder, check=True)
        sp.run([exe], cwd=folder, check=True)
    for target in ['brown', 'standard']:
        standard = target == 'standard'
        if standard and key == 'spectrum_tools':
            continue
        headers = Path(target) / 'core/src'
        app = 'SDR++.app' if standard else 'SDR++Brown.app'
        out = Path('build') / target / (key + '.dylib')
        out.parent.mkdir(parents=True, exist_ok=True)
        sp.run(flags + (['-DSDRPP_STANDARD'] if standard else []) +
               [f'-I{headers}', f'-I{headers}/imgui', f'-I{headers}/implot',
                '-I/opt/homebrew/include', '-dynamiclib', f'-L/Applications/{app}/Contents/Frameworks',
                '-lsdrpp_core', '-lsqlite3', '-Wl,-rpath,@executable_path/../Frameworks',
                '-framework', 'OpenGL', folder / 'plugin.cpp', '-o', out], check=True)
        print('Built', out, flush=True)


if __name__ == '__main__':
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        list(pool.map(build, MODULES))
