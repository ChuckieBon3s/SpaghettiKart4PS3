"""Generate private build inputs from the pinned SpaghettiKart checkout."""
import pathlib, sys, zipfile
root=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else 'upstream')
source=(root/'src/code_80005FD0.c').read_text()
out=pathlib.Path('build')
out.mkdir(exist_ok=True)
chunks=[]
for sig in ('s32 process_path_data(', 's32 is_path_point_in_range('):
    i=source.index(sig)
    chunks.append(source[i:source.index('\n}',i)+2])
(out/'path.inc').write_text('\n'.join(chunks)+'\n')
assets=root/'assets'
assert (assets/'mods.toml').is_file()
with zipfile.ZipFile(out/'spaghetti.o2r','w',zipfile.ZIP_DEFLATED) as archive:
    for p in sorted(assets.rglob('*')):
        if p.is_file() and not p.is_symlink(): archive.write(p,p.relative_to(assets).as_posix())
with zipfile.ZipFile(out/'spaghetti.o2r') as archive:
    assert archive.testzip() is None
    print(len(archive.namelist()),'engine files')
