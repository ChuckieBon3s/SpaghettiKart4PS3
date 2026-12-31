import struct
from zipfile import ZipFile, ZIP_DEFLATED
with ZipFile('build/fixture.o2r','w',ZIP_DEFLATED) as z:
    for order in ('<','>'):
        data=struct.pack(order+'4xII52xI',0x50415453,0,5)
        for x,y in [(-50,1),(20,2),(30,4),(50,1)]:
            data+=struct.pack(order+'hhhH',x,0,y,300)
        data+=struct.pack(order+'hhhH',-32768,-32768,-32768,0)
        z.writestr('tracks/test'+order,data)
    z.writestr('tracks/truncated',data[:-1])
