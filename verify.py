"""Compare the local pkg directory with the files extracted by PSL1GHT."""
import pathlib, subprocess, tempfile
here=pathlib.Path(__file__).resolve().parent
pkg=here/'SpaghettiKart-PS3-TrackProbe-0.2.pkg'
with tempfile.TemporaryDirectory() as d:
    subprocess.run(['pkg','-x',pkg],cwd=d,check=True)
    root=pathlib.Path(d)/'UP0001-SPKT00001_00-SPAGHETTIKART001'
    src=here/'build/pkg'
    paths=lambda p:{f.relative_to(p) for f in p.rglob('*') if f.is_file()}
    assert paths(root)==paths(src) and (root/'USRDIR/EBOOT.BIN').is_file()
    for name in paths(src):
        source=(src/name).read_bytes()
        data=(root/name).read_bytes()
        assert data==source or (name.name=='EBOOT.BIN' and data in (source+bytes(16),source+bytes(32))),name
print("Verified PS3 package contents")
