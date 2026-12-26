from pathlib import Path
for path in sorted(Path('original').rglob('*.pd')):
    print('{"'+path.relative_to('original').as_posix()+'",R"PATCH('+path.read_text()+')PATCH"},')
