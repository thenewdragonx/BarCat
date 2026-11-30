"""CI-only binary audit; no dependency of the C++ library."""
import argparse, hashlib, json, pathlib, re, subprocess
p=argparse.ArgumentParser(); p.add_argument('sdk',type=pathlib.Path); p.add_argument('--kit',required=True); p.add_argument('--output',type=pathlib.Path,required=True); a=p.parse_args()
def run(*args):
    return subprocess.check_output(args,text=True,errors='replace')
report={'files':{},'binaries':{}}
for f in sorted(a.sdk.rglob('*')):
    if not f.is_file(): continue
    key=f.relative_to(a.sdk).as_posix(); report['files'][key]=hashlib.sha256(f.read_bytes()).hexdigest()
    if f.suffix.lower()=='.dll':
        if a.kit=='msvc': report['binaries'][key]={'exports':run('dumpbin','/exports',str(f)),'dependencies':run('dumpbin','/dependents',str(f))}
        else:
            raw=run('objdump','-p',str(f)); exports=set(re.findall(r'^\s*\[\s*\d+\]\s+(?:\+base\[\s*\d+\]\s+\w+\s+)?(\S+)\s*$',raw.split('[Ordinal/Name Pointer] Table')[-1].split('The Function Table')[0],re.M))
            libs=list(a.sdk.rglob('*BarCat*.a')); imports=set()
            for lib in libs: imports.update(re.findall(r'\b__imp_(\S+)',run('nm','-g','--defined-only',str(lib))))
            report['binaries'][key]={'exports':sorted(exports),'dependencies':re.findall(r'DLL Name: (\S+)',raw),'missing_imports':sorted(exports-imports),'extra_imports':sorted(imports-exports)}
    elif '.so' in f.name and not f.is_symlink(): report['binaries'][key]={'dynamic':run('readelf','-d',str(f))}
    elif f.suffix=='.dylib' and not f.is_symlink(): report['binaries'][key]={'dependencies':run('otool','-L',str(f))}
a.output.write_text(json.dumps(report,indent=2),encoding='utf-8')
if not report['binaries']: raise SystemExit('No shared binaries found')
for b in report['binaries'].values():
    if 'missing_imports' in b and (not b['exports'] or b['missing_imports'] or b['extra_imports']): raise SystemExit('DLL/import mismatch')
