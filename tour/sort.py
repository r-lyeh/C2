from pathlib import Path
import re
import uuid

pattern = re.compile(r"demo_\d+_.+\..+")

files = sorted(
    (p for p in Path(".").iterdir() if p.is_file() and pattern.fullmatch(p.name)),
    key=lambda p: p.name,
)

print(f"Found {len(files)} files")

# Build the new names, preserving everything after the original number.
renames = []
for i, path in enumerate(files, start=1):
    suffix = path.name.split("_", 2)[2]
    target = path.with_name(f"demo_{i:02d}_{suffix}")
    renames.append((path, target))

# Avoid overwriting any file not included in this rename operation.
source_paths = {src for src, _ in renames}
if any(dst.exists() and dst not in source_paths for _, dst in renames):
    raise FileExistsError("A target filename already exists; no files were renamed.")

# Move via temporary names so renumbering cannot cause filename collisions.
temporary = [(src, src.with_name(f".rename-{uuid.uuid4().hex}")) for src, _ in renames]
for src, temp in temporary:
    src.rename(temp)

for (_, target), (_, temp) in zip(renames, temporary):
    temp.rename(target)
