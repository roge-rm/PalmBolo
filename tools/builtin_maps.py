"""Build the Palm resources and Windows map arrays in the same order."""
from pathlib import Path
import re

out = Path("build/art")
out.mkdir(parents=True, exist_ok=True)
maps = [line.split(maxsplit=1) for line in Path("res/maps.txt").read_text().splitlines()]
assert maps[0] == ["everard", "Everard Island"]
assert len(set(key for key, name in maps)) == len(maps)
assert len(set(name.lower() for key, name in maps)) == len(maps)
first = int(re.search(r"#define EverardMapRes\s+(\d+)", Path("src/resource.h").read_text())[1])
names = []
resources = []
arrays = []
for i, (key, name) in enumerate(maps):
    assert re.fullmatch("[a-z0-9]+", key) and re.fullmatch("[A-Za-z0-9 ]{1,16}", name)
    data = Path(f"res/{key}.map").read_bytes()
    assert data.startswith(b"BMAPBOLO\x01") and 0 < data[11] <= 16 and len(data) <= 65535
    names.append(f'"{name}"')
    resources.append(f'DATA "Mapd" ID {first+i} "../res/{key}.map"')
    arrays.append(f"static const uint8_t island{i}[] = {{")
    for j in range(0, len(data), 32):
        arrays.append(",".join(map(str, data[j:j+32])) + ",")
    arrays.append("};")

ids = [f"island{i}" for i in range(len(maps))]
arrays.append("static const uint8_t *const builtinData[BUILTIN_MAPS] = {" + ", ".join(ids) + "};")
arrays.append("static const unsigned int builtinSize[BUILTIN_MAPS] = {" +
              ", ".join(f"sizeof({key})" for key in ids) + "};")
(out / "mapcatalog.h").write_text(f"#define BUILTIN_MAPS {len(maps)}\n#define BUILTIN_NAMES {{" +
                                  ", ".join(names) + "}\n")
(out / "maps.rcp").write_text("\n".join(resources) + "\n")
(out / "builtin.h").write_text("\n".join(arrays) + "\n")
