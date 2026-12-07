"""Package only the course project and its offline dependencies; excludes local build state."""
from pathlib import Path
import zipfile, json
ROOT=Path(__file__).resolve().parents[1]
test=json.loads((ROOT/'docs/self-test.json').read_text())
manifest=json.loads((ROOT/'screenshots/capture-manifest.json').read_text())
assert test['result']=='PASS' and test['seeds']==250
assert manifest['glErrors']==0 and len(manifest['photos'])>=6
for item in manifest['photos']:assert (ROOT/'screenshots'/item['file']).is_file()
for file in ['release/TheQuietAnnex.exe','release/shaders/scene.vert','release/shaders/scene.frag','TheQuietAnnex.sln','TheQuietAnnex.vcxproj','include/Shader.h','include/Camera.h','docs/项目说明.pdf']:
    assert (ROOT/file).is_file(),file
for file in ROOT.glob('*.cmd'):
    assert not any(b<32 and b not in [10,13,9] for b in file.read_bytes()),file
out=ROOT/'deliverables';out.mkdir(exist_ok=True)
environment=out/'OpenGL环境包.zip'
with zipfile.ZipFile(environment,'w',zipfile.ZIP_DEFLATED) as archive:
    for file in (ROOT/'vendor').rglob('*'):
        if file.is_file():archive.write(file,file.relative_to(ROOT))
    for relative in ['docs/环境部署教程.md','THIRD_PARTY.md']:
        archive.write(ROOT/relative,relative)
full=ROOT.parent/'后室场景_完整作业.zip'
excluded={'.git','.vs','build','bin','__pycache__'}
with zipfile.ZipFile(full,'w',zipfile.ZIP_DEFLATED) as archive:
    for file in ROOT.rglob('*'):
        if not file.is_file():continue
        relative=file.relative_to(ROOT)
        if any(part in excluded for part in relative.parts) or file.suffix in {'.tga','.log','.user','.suo'}:continue
        archive.write(file,'Backrooms/'+relative.as_posix())
with zipfile.ZipFile(full) as archive:
    assert archive.testzip() is None
    assert not any('/.git/' in name or '/build/' in name for name in archive.namelist())
    print('Complete package files:',len(archive.namelist()))
print('Environment:',environment,environment.stat().st_size)
print('Complete project:',full,full.stat().st_size)
