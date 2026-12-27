from pathlib import Path


def add_delay_reset(text):
    # Add a private receiver to the embedded copy only. Pd instances are isolated.
    start = text.index(" delay 0;\n") + len(" delay 0;\n")
    end = text.index("#X connect", start)
    objects = text[start:end].splitlines()
    targets = [i for i, obj in enumerate(objects)
               if any(kind in obj.split() for kind in ("delwrite~", "hip~", "lop~"))]
    if len(targets) != 8:
        raise ValueError("Check delay graph before embedding")
    receiver = len(objects)
    reset = ("#X obj 800 600 r lgk-clear-delay;\n#X msg 800 630 clear;\n"
             f"#X connect {receiver} 0 {receiver+1} 0;\n")
    for target in targets:
        reset += f"#X connect {receiver+1} 0 {target} 0;\n"
    return text[:end] + reset + text[end:]


for path in sorted(Path('original').rglob('*.pd')):
    text = path.read_text()
    if path.name == 'LIRA-8.pd':
        text = add_delay_reset(text)
    print('{"'+path.relative_to('original').as_posix()+'",R"PATCH('+text+')PATCH"},')
