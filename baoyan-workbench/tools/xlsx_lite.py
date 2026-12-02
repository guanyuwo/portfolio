import zipfile, re
from xml.etree import ElementTree as ET
NS='{http://schemas.openxmlformats.org/spreadsheetml/2006/main}'
RNS='{http://schemas.openxmlformats.org/officeDocument/2006/relationships}'

def col_idx(ref):
    m=re.match(r'([A-Z]+)', ref)
    n=0
    for ch in m.group(1):
        n=n*26+ord(ch)-64
    return n-1

def read_xlsx(path, max_rows=None):
    z=zipfile.ZipFile(path)
    shared=[]
    if 'xl/sharedStrings.xml' in z.namelist():
        root=ET.fromstring(z.read('xl/sharedStrings.xml'))
        for si in root.findall(NS+'si'):
            shared.append(''.join(t.text or '' for t in si.iter(NS+'t')))
    wb=ET.fromstring(z.read('xl/workbook.xml'))
    rels={}
    if 'xl/_rels/workbook.xml.rels' in z.namelist():
        r=ET.fromstring(z.read('xl/_rels/workbook.xml.rels'))
        for rel in r:
            rels[rel.get('Id')]=rel.get('Target')
    out={}
    for sh in wb.find(NS+'sheets'):
        name=sh.get('name'); rid=sh.get(RNS+'id')
        tgt=rels.get(rid,'')
        if not tgt: continue
        p='xl/'+tgt.lstrip('/').replace('xl/','') if not tgt.startswith('xl/') else tgt
        p=p.lstrip('/')
        if p not in z.namelist():
            cand=[n for n in z.namelist() if n.endswith(tgt.split('/')[-1])]
            if not cand: continue
            p=cand[0]
        root=ET.fromstring(z.read(p))
        rows=[]
        for row in root.iter(NS+'row'):
            cells={}
            for c in row.findall(NS+'c'):
                ref=c.get('r') or ''
                t=c.get('t')
                v=c.find(NS+'v')
                isel=c.find(NS+'is')
                val=None
                if t=='s' and v is not None:
                    val=shared[int(v.text)]
                elif t=='inlineStr' and isel is not None:
                    val=''.join(x.text or '' for x in isel.iter(NS+'t'))
                elif v is not None:
                    val=v.text
                if val is not None and val!='':
                    cells[col_idx(ref)]=val
            if cells:
                width=max(cells)+1
                rows.append([cells.get(i,'') for i in range(width)])
            if max_rows and len(rows)>=max_rows: break
        out[name]=rows
    return out

if __name__=='__main__':
    import sys
    d=read_xlsx(sys.argv[1], max_rows=int(sys.argv[2]) if len(sys.argv)>2 else 8)
    for k,v in d.items():
        print('==',k,len(v))
        for r in v[:int(sys.argv[2]) if len(sys.argv)>2 else 8]:
            print([str(x)[:30] for x in r])
