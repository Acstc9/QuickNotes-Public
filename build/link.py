#!/usr/bin/env python3
"""Minimal single-object AMD64 PE linker for the freestanding QuickNotes viewer.

Usage: python3 link.py viewer.obj imports.txt QuickNotes.exe
Each line of imports.txt names a DLL followed by its imported functions.
Only supports the subset of COFF generated for this project by clang.
"""
from pathlib import Path
import struct, sys, collections

BASE = 0x140000000
def align(n, a): return (n+a-1) & -a
def pack(fmt,*v): return struct.pack('<'+fmt,*v)
def get(fmt,b,i): return struct.unpack_from('<'+fmt,b,i)
def put(fmt,b,i,*v): struct.pack_into('<'+fmt,b,i,*v)

class Section:
    def __init__(self,name,flags):
        self.name,self.flags,self.data,self.size=name,flags,bytearray(),0
    def add(self,data,a=1,count=None):
        pos=align(self.size,a)
        if data:
            self.data.extend(bytes(pos-len(self.data)))
            self.data.extend(data)
        self.size=pos+(len(data) if count is None else count)
        return pos

def main(obj,imports,output):
    b=Path(obj).read_bytes()
    cpu,n,_,sym,ns,opt,_=get('HHIIIHH',b,0)
    assert cpu==0x8664 and opt==0, 'expected AMD64 COFF object'
    strings=sym+ns*18
    def string(i):
        return b[strings+i:b.index(0,strings+i)].decode()
    text=Section('.text',0x60000020)
    ro=Section('.rdata',0x40000040)
    data=Section('.data',0xc0000040)
    pdata=Section('.pdata',0x40000040)
    idata=Section('.idata',0xc0000040)
    reloc=Section('.reloc',0x42000040)
    groups={'.text':text,'.rdata':ro,'.xdata':ro,'.data':data,'.bss':data,'.pdata':pdata}
    chunks={}
    pending=[]
    for i in range(1,n+1):
        name,_,_,size,start,rp,_,nr,_,flags=get('8sIIIIIIHHI',b,20+40*(i-1))
        name=name.rstrip(b'\0').decode()
        if name.startswith('/'): name=string(int(name[1:]))
        name=name.split('$')[0]
        if name in ('.debug','.llvm_addrsig','.drectve') or not size: continue
        if name not in groups: raise ValueError('Unsupported COFF section '+name)
        a=1<<max(0,((flags>>20)&15)-1)
        pending.append((name=='.bss',i,groups[name],a,size,start,rp,nr))
    # Reserve zero-filled globals at the end of .data without storing zeros.
    for zero,i,section,a,size,start,rp,nr in sorted(pending):
        offset=section.add(b'' if zero else b[start:start+size],a,size)
        chunks[i]=(section,offset,rp,nr)
    symbols={}
    required=set()
    i=0
    while i<ns:
        name,value,index,_,_,aux=get('8sIhHBB',b,sym+18*i)
        name=string(get('I',name,4)[0]) if name[:4]==bytes(4) else name.rstrip(b'\0').decode('utf8','replace')
        symbols[i]=(name,value,index)
        if index==0: required.add(name)
        i+=aux+1

    dlls={}
    for line in Path(imports).read_text().splitlines():
        fields=line.partition('#')[0].split()
        if fields:
            for f in fields[1:]:
                if '__imp_'+f in required:
                    dlls.setdefault(fields[0],[]).append(f)
                    required.remove('__imp_'+f)
    if required: raise ValueError('Unresolved symbols: '+', '.join(sorted(required)))
    sections=[s for s in (text,ro,data,pdata) if s.size]+[idata,reloc]
    headers=align(128+24+240+40*len(sections),512)
    cursor=align(headers,4096)
    for s in sections[:-1]:
        s.rva=cursor
        cursor+=align(s.size,4096)
    imported={}
    dirs=[(0,0)]*16
    if pdata.size: dirs[3]=(pdata.rva,pdata.size)
    desc=idata.add(bytes(20*(len(dlls)+1)))
    dirs[1]=(idata.rva,idata.size)
    table_size=sum(8*(len(fs)+1) for fs in dlls.values())
    iat=idata.add(bytes(table_size),8)
    ilt=idata.add(bytes(table_size),8)
    dirs[12]=(idata.rva+iat,table_size)
    for dll,fs in dlls.items():
        name=idata.add(dll.encode()+b'\0')
        put('IIIII',idata.data,desc,idata.rva+ilt,0,0,idata.rva+name,idata.rva+iat)
        desc+=20
        for f in fs:
            hint=idata.add(b'\0\0'+f.encode()+b'\0',2)
            put('Q',idata.data,iat,idata.rva+hint)
            put('Q',idata.data,ilt,idata.rva+hint)
            imported['__imp_'+f]=idata.rva+iat
            iat+=8
            ilt+=8
        iat+=8
        ilt+=8
    reloc.rva=cursor+align(idata.size,4096)
    def resolve(symbol):
        name,value,index=symbol
        if index==0: return imported[name]
        s,offset,_,_=chunks[index]
        return s.rva+offset+value
    entry=resolve(next(v for v in symbols.values() if v[0]=='mainCRTStartup'))
    pages=collections.defaultdict(list)
    for s,offset,rp,nr in chunks.values():
        for j in range(nr):
            pos,si,kind=get('IIH',b,rp+10*j)
            pos+=offset
            target=resolve(symbols[si])
            here=s.rva+pos
            if kind==1: # ADDR64
                put('Q',s.data,pos,BASE+target+get('q',s.data,pos)[0])
                pages[here&~4095].append(0xa000|(here&4095))
            elif kind==3: # ADDR32NB
                put('I',s.data,pos,target+get('i',s.data,pos)[0])
            elif 4<=kind<=9: # REL32 through REL32_5
                put('i',s.data,pos,target-here-kind+get('i',s.data,pos)[0])
            else: raise ValueError('Unsupported AMD64 relocation '+str(kind))
    if pdata.size:
        assert pdata.size%12==0
        rows=sorted(struct.iter_unpack('<III',pdata.data))
        assert all(lo<hi for lo,hi,_ in rows)
        pdata.data[:]=b''.join(pack('III',*r) for r in rows)
    if not pages: pages[0]=[0] # position-independent image, no absolute pointers
    for page,items in sorted(pages.items()):
        if len(items)%2: items.append(0)
        reloc.add(pack('II'+'H'*len(items),page,8+len(items)*2,*items))
    dirs[5]=(reloc.rva,reloc.size)

    image=bytearray(headers)
    image[:2]=b'MZ'
    put('I',image,60,128)
    put('4sHHIIIHH',image,128,b'PE\0\0',0x8664,len(sections),0,0,0,240,0x22)
    p=152
    raw=lambda s:align(len(s.data),512)
    put('HBBIIIIIQII',image,p,0x20b,1,0,raw(text),sum(map(raw,sections[1:])),
        max(0,data.size-raw(data)),entry,text.rva,BASE,4096,512)
    put('HHHHHHIIIIHHQQQQII',image,p+40,6,1,0,0,6,1,0,align(reloc.rva+reloc.size,4096),
        headers,0,2,0x8160,0x200000,4096,0x100000,4096,0,16)
    for i,d in enumerate(dirs): put('II',image,p+112+i*8,*d)
    for i,s in enumerate(sections):
        put('8sIIIIIIHHI',image,p+240+i*40,s.name.encode(),s.size,s.rva,raw(s),
            len(image) if raw(s) else 0,0,0,0,0,s.flags)
        image.extend(s.data.ljust(raw(s),b'\0'))
    Path(output).write_bytes(image)
    print(f'{output}: {len(image)} bytes, {len(imported)} imports, entry RVA {entry:#x}')

if __name__=='__main__': main(*sys.argv[1:])
