"""Run E021's six original-data component regressions with host GCC.

Usage: python tests/e021_component_acceptance.py PATH_TO_EXTRACTED_DISC1
These are controlled host tests, not a Vita runtime acceptance test.
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('disc', type=Path)
    parser.add_argument('--cxx', default=os.environ.get('CXX', 'g++'),
                        help='Host C++ compiler executable (not Vita cross-compiler)')
    parser.add_argument('--no-sanitizers', action='store_true',
                        help='Explicit fallback for hosts without ASan/UBSan')
    args = parser.parse_args()
    repo = Path(__file__).resolve().parents[1]
    disc = args.disc.resolve()
    required = ('TWN_E021.PRG', '1ST_READ.PRG', 'E021.EPK', 'DRAGONM1.MCB',
                'EVT021MP.MCB', 'EVT021MP.CGB', 'EVT021.SCB', 'EVT021.PNB', 'SPACE.PNB')
    for name in required:
        if not (disc / name).is_file():
            parser.error(f'Missing original Disc 1 input: {disc / name}')
    prg = disc / 'TWN_E021.PRG'
    mcb = disc / 'EVT021MP.MCB'
    cgb = disc / 'EVT021MP.CGB'
    cases = (
        ('e021_palette_draw_test', [prg]),
        ('e021_background_init_test', [disc]),
        ('e021_timed_effect_task_test', [prg, mcb]),
        ('e021_effect_sprite_test', [prg, cgb]),
        ('e021_effect_model_test', [prg, mcb, cgb]),
        ('e021_morph_task_test', [prg, disc / 'DRAGONM1.MCB', disc / 'E021.EPK']),
    )
    flags = ['-std=c++17', '-Wall', '-Wextra', '-Werror', '-O1', '-g']
    env = dict(os.environ)
    if not args.no_sanitizers:
        flags += ['-fsanitize=address,undefined', '-no-pie']
        env.update(ASAN_OPTIONS='halt_on_error=1', UBSAN_OPTIONS='halt_on_error=1')
    print('Host sanitizers: ' + ('OFF (explicit opt-out)' if args.no_sanitizers else 'ASan/UBSan'), flush=True)
    with tempfile.TemporaryDirectory(prefix='lagi-e021-components-') as tmp:
        root = Path(tmp)
        stubs = root / 'stubs'
        # The morph fixture supplies controlled native model/task types itself.
        for name in ('processModel.h', 'kernel/fileBundle.h',
                     'kernel/graphicalObject.h', 'audio/systemSounds.h'):
            path = stubs / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text('')
        for name, inputs in cases:
            exe = root / (name + ('.exe' if os.name == 'nt' else ''))
            print(f'BUILD {name}', flush=True)
            subprocess.run([args.cxx, *flags, '-I' + str(repo / 'include'),
                            '-I' + str(stubs), str(repo / 'tests' / (name + '.cpp')),
                            '-o', str(exe)], check=True)
            subprocess.run([str(exe), *map(str, inputs)], check=True, env=env)
            print(f'PASS  {name}', flush=True)
    print(f'{len(cases)}/{len(cases)} component suites passed; Vita build/runtime not tested.', flush=True)


if __name__ == '__main__':
    main()
