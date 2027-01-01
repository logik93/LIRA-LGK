from struct import unpack_from
from hashlib import sha256
from pathlib import Path
import plistlib
for plugin in Path("bin/mac").glob("LYRA-LGK.*"):
    root=plugin/'Contents'
    data=(root/'MacOS/LYRA-LGK').read_bytes()
    assert unpack_from('>II',data)==(0xcafebabe,2)
    for i in range(2):
        cpu,sub,off,sz,al=unpack_from('>5I',data,8+i*20)
        block=data[off:off+sz]
        n=unpack_from('<I',block,16)[0]
        offset=32
        sig=None
        for _ in range(n):
            op,length=unpack_from('<II',block,offset)
            if op==0x1d: sig=unpack_from('<I',block,offset+8)[0]
            offset+=length
        assert sig
        cd=unpack_from('>I',block,sig+16)[0]+sig
        magic,length,version,flags,h,ident,special,count,limit=unpack_from('>9I',block,cd)
        assert magic==0xfade0c02 and flags&2 and limit==sig
        assert block[cd+ident:].split(b'\0')[0].decode()==plistlib.loads((root/'Info.plist').read_bytes())['CFBundleIdentifier']
        step=1<<block[cd+39]
        for j in range(count):
            assert sha256(block[j*step:min(limit,(j+1)*step)]).digest()==block[cd+h+32*j:cd+h+32*(j+1)]
        for idx,file in [(1,'Info.plist'),(3,'_CodeSignature/CodeResources')]:
            assert sha256((root/file).read_bytes()).digest()==block[cd+h-32*idx:cd+h-32*(idx-1)]
        print(plugin,hex(cpu),count,'code pages, Info.plist and resources verified')
