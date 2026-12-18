#!/usr/bin/env python3
"""Add independently validated converted levels to an OpenEgg savedata TOC."""
import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import shutil
import tempfile
import zlib


def atomic_write(path, content, mode=0o600):
    fd, tmp = tempfile.mkstemp(prefix='.' + path.name + '.', dir=path.parent)
    try:
        os.fchmod(fd, mode)
        with os.fdopen(fd, 'wb') as f:
            f.write(content); f.flush(); os.fsync(f.fileno())
        os.replace(tmp, path)
    finally:
        if os.path.exists(tmp): os.unlink(tmp)


def write_new(path, content):
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    try:
        with os.fdopen(fd, 'wb') as f:
            f.write(content); f.flush(); os.fsync(f.fileno())
    except Exception:
        path.unlink(missing_ok=True)
        raise


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--converted', required=True, type=Path)
    ap.add_argument('--results', required=True, type=Path, help='validation JSON from the local OpenEgg checks')
    ap.add_argument('--source-levels', required=True, type=Path, help='user-supplied source levels, used only for thumbnails')
    ap.add_argument('--generated-thumbnails', type=Path, help='optional play-mode thumbnails when the source has none')
    ap.add_argument('--title-prefix', default='Converted: ', help='prefix for new level titles')
    ap.add_argument('--savedata', required=True, type=Path)
    ap.add_argument('--apply', action='store_true', help='write files and update the level list; default is a preview')
    args = ap.parse_args()
    directory=args.savedata/'myLevels'; toc_path=directory/'toc.json'
    if not toc_path.is_file(): ap.error('existing myLevels/toc.json is required')
    raw=toc_path.read_bytes()
    toc=json.loads(raw.rstrip(b'\0'))
    if not isinstance(toc,dict) or not isinstance(toc.get('levels'),list): ap.error('unexpected TOC structure')
    rows=json.loads(args.results.read_text())
    results={}
    for row in rows: results.setdefault(row['name'],{})[row['mode']]=row['status']
    titles={str(row.get('title','')) for row in toc['levels'] if isinstance(row,dict)}
    used=set()
    for row in toc['levels']:
        if isinstance(row,dict):
            try: used.add(int(row['index']))
            except (KeyError,TypeError,ValueError): ap.error('existing level has an invalid index')
    for path in directory.iterdir():
        if path.name.split('.')[0].isdigit(): used.add(int(path.name.split('.')[0]))
    next_id=max(int(toc.get('nextUniqueID',0)),max(used,default=-1)+1)
    staged=[]; skipped=[]
    for file in sorted(args.converted.glob('*.json.z')):
        name=file.name[:-len('.json.z')]; title=args.title_prefix+name
        if title in titles or 'Converted: '+name in titles or 'Imported: '+name in titles:
            skipped.append((name,'already present')); continue
        if results.get(name,{}).get('play')!='PASS' or results.get(name,{}).get('edit')!='PASS':
            skipped.append((name,'play and editor checks not both passing')); continue
        raw_level=file.read_bytes(); level=json.loads(zlib.decompress(raw_level))
        thumbnail=args.source_levels/(name+'.png')
        if not thumbnail.is_file() and '__snapshot_' in name:
            thumbnail=args.source_levels/(name.rsplit('__snapshot_',1)[0]+'.png')
        if not thumbnail.is_file() and args.generated_thumbnails:
            thumbnail=args.generated_thumbnails/(name+'.png')
        image=thumbnail.read_bytes() if thumbnail.is_file() else b''
        timestamp=str(int(datetime.now(timezone.utc).timestamp()))
        entry={'title':title,'author':'Imported','index':next_id,'creationTime':timestamp,'lastModified':timestamp,
               'levelSize':len(raw_level),'screenshotSize':len(image),'audioSize':0,'bpm':level.get('bpm',100)}
        staged.append((next_id,raw_level,image,entry));titles.add(title);next_id+=1
    print('Ready to import:',len(staged),'Skipped:',len(skipped))
    for _,_,_,entry in staged: print('  ',entry['title'],'->',entry['index'])
    for name,reason in skipped: print('  SKIP',name,':',reason)
    if not args.apply or not staged: return
    if toc_path.read_bytes()!=raw: raise RuntimeError('TOC changed during preparation; nothing was imported')
    new_toc=dict(toc);new_toc['levels']=toc['levels']+[item[3] for item in staged];new_toc['nextUniqueID']=next_id
    encoded=(json.dumps(new_toc,ensure_ascii=False,indent=4)+'\n').encode()
    if raw.endswith(b'\0') and len(encoded)<len(raw): encoded+=b'\0'*(len(raw)-len(encoded))
    backup=directory/('toc.before-legacy-import-'+datetime.now().strftime('%Y%m%d-%H%M%S')+'.json.bak')
    if backup.exists(): raise RuntimeError('backup already exists')
    created=[]
    try:
        write_new(backup,raw)
        for index,level,image,_ in staged:
            target=directory/(str(index)+'.json.z')
            if target.exists(): raise RuntimeError(f'{target} already exists')
            write_new(target,level);created.append(target)
            if image:
                target=directory/(str(index)+'.png')
                if target.exists(): raise RuntimeError(f'{target} already exists')
                write_new(target,image);created.append(target)
        if toc_path.read_bytes()!=raw: raise RuntimeError('TOC changed during import')
        atomic_write(toc_path,encoded, toc_path.stat().st_mode & 0o777)
    except Exception:
        for path in created: path.unlink(missing_ok=True)
        raise
    print('Imported',len(staged),'levels; original TOC backup:',backup)

if __name__=='__main__': main()
