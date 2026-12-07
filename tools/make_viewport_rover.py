#!/usr/bin/env python3
"""Generate the original, self-contained SpatialUI demo GLB (no dependencies)."""
import json
import math
import struct
import sys
import zlib
from pathlib import Path

blob = bytearray()
views, accessors, meshes, nodes, materials = [], [], [], [], []


def view(data):
    blob.extend(bytes(-len(blob) % 4))
    views.append(dict(buffer=0, byteOffset=len(blob), byteLength=len(data)))
    blob.extend(data)
    return len(views)-1


def accessor(data, kind, count, shape):
    accessors.append(dict(bufferView=view(data), componentType=kind, count=count, type=shape))
    return len(accessors)-1


def floats(data):
    return struct.pack('<'+'f'*len(data), *data)


def material(name, rgb, metal=0, rough=.5, texture=False):
    pbr = dict(baseColorFactor=[*rgb, 1], metallicFactor=metal, roughnessFactor=rough)
    if texture:
        pbr['baseColorTexture'] = {'index': 0}
    materials.append(dict(name=name, pbrMetallicRoughness=pbr))
    return len(materials)-1


def mesh(name, vertices, normals, uv, inds, mat, center):
    attributes = dict(POSITION=accessor(floats(vertices), 5126, len(vertices)//3, 'VEC3'),
             NORMAL=accessor(floats(normals), 5126, len(normals)//3, 'VEC3'),
             TEXCOORD_0=accessor(floats(uv), 5126, len(uv)//2, 'VEC2'))
    # glTF's front faces are counter-clockwise from the outward normal.
    for i in range(0, len(inds), 3):
        a, b, c = (3*inds[i+j] for j in range(3))
        u = [vertices[b+j]-vertices[a+j] for j in range(3)]
        v = [vertices[c+j]-vertices[a+j] for j in range(3)]
        cross = [u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]]
        if sum(cross[j]*normals[a+j] for j in range(3)) < 0:
            inds[i+1], inds[i+2] = inds[i+2], inds[i+1]
    ix = accessor(struct.pack('<'+'H'*len(inds), *inds), 5123, len(inds), 'SCALAR')
    meshes.append(dict(name=name, primitives=[dict(attributes=attributes, indices=ix, material=mat)]))
    nodes.append(dict(name=name, mesh=len(meshes)-1, translation=center))


def box(name, center, span, mat):
    vertices, normals, uv, inds = [], [], [], []
    for axis in range(3):
        tangents = [i for i in range(3) if i != axis]
        for sign in (-1, 1):
            start = len(vertices)//3
            for x, y in ((-1, -1), (-1, 1), (1, 1), (1, -1)):
                p, n = [0, 0, 0], [0, 0, 0]
                p[axis], n[axis] = sign*span[axis]/2, sign
                p[tangents[0]], p[tangents[1]] = x*span[tangents[0]]/2, y*span[tangents[1]]/2
                vertices.extend(p)
                normals.extend(n)
                uv.extend(((x+1)/2, (y+1)/2))
            inds.extend(start+i for i in (0, 1, 2, 0, 2, 3))
    mesh(name, vertices, normals, uv, inds, mat, center)


def cylinder(name, center, radius, length, mat, axis=0, sides=24):
    vertices, normals, uv, inds = [], [], [], []
    tangents = [i for i in range(3) if i != axis]
    for ring in (-1, 1):
        for i in range(sides+1):
            t = math.tau*i/sides
            p, n = [0, 0, 0], [0, 0, 0]
            p[axis] = ring*length/2
            for j, f in zip(tangents, (math.cos(t), math.sin(t))):
                p[j], n[j] = radius*f, f
            vertices.extend(p)
            normals.extend(n)
            uv.extend((i/sides, (ring+1)/2))
    for i in range(sides):
        a, b = i, i+sides+1
        inds.extend((a, a+1, b, a+1, b+1, b))
    for ring in (-1, 1):
        start = len(vertices)//3
        for i in range(sides):
            t = math.tau*i/sides
            p, n = [0, 0, 0], [0, 0, 0]
            p[axis], n[axis] = ring*length/2, ring
            p[tangents[0]], p[tangents[1]] = radius*math.cos(t), radius*math.sin(t)
            vertices.extend(p)
            normals.extend(n)
            uv.extend(((math.cos(t)+1)/2, (math.sin(t)+1)/2))
        for i in range(1, sides-1):
            inds.extend((start, start+i, start+i+1))
    mesh(name, vertices, normals, uv, inds, mat, center)


def chunk(name, data):
    return struct.pack('>I', len(data))+name+data+struct.pack('>I', zlib.crc32(name+data))


rows = bytearray()
for y in range(96):
    rows.append(0)
    for x in range(128):
        line = x%16 in (0, 1) or y%24 in (0, 1)
        scan = y%24//5
        rows.extend((21, 71, 90) if line else (22+scan*3, 116+scan*7, 163+scan*9))
png = (b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', struct.pack('>IIBBBBB', 128, 96, 8, 2, 0, 0, 0))
       +chunk(b'IDAT', zlib.compress(rows))+chunk(b'IEND', b''))
iv = view(png)

cream = material('Porcelain enamel', (.78, .59, .36), .12, .39)
orange = material('Signal orange', (.95, .23, .046), .14, .34)
coal = material('Rubber', (.045, .061, .075), .0, .9)
steel = material('Brushed alloy', (.50, .58, .64), .62, .3)
black = material('Graphite housing', (.089, .14, .18), .32, .48)
cyan = material('Coated optical glass', (.03, .42, .56), .30, .16)
panel = material('Photovoltaic grid', (.92, .98, 1.), .23, .39, True)
cream_white = material('Light ceramic', (.87,.83,.67), .05, .35)

box('Chassis • enamel armor', (0, .68, 0), (1.71, .47, 1.82), cream)
box('Lower skid', (0, .46, 0), (1.60, .18, 1.69), black)
box('Front bumper', (0, .57, 1), (1.80, .13, .24), steel)
box('Rear bumper', (0, .55, -.99), (1.77, .12, .18), orange)
box('Solar array • embedded PNG texture', (0, .925, -.32), (1.57, .052, .98), panel)
box('Array spine', (0, .963, -.32), (.038, .02, 1.01), steel)
for x in (-1, 1):
    for z in (-.76, .76):
        name = ('Port' if x<0 else 'Starboard')+(' forward' if z>0 else ' rear')
        cylinder(name+' wheel', (x*1.01, .38, z), .365, .24, coal, sides=20)
        cylinder(name+' alloy hub', (x*1.149, .38, z), .246, .079, steel, sides=24)
        cylinder(name+' orange bearing', (x*1.20, .38, z), .13, .04, orange, sides=20)
        cylinder(name+' center lock', (x*1.23, .38, z), .045, .044, black, sides=12)
        for i in range(12):
            q = math.tau*i/12
            box(name+' tread', (x*1.04, .38+.352*math.cos(q), z+.352*math.sin(q)), (.255, .046, .046), coal)
    box('Side heat shield', (x*.88, .72, .0), (.112, .29, .81), orange)
    box('Side inset', (x*.949, .72, .03), (.026, .10, .61), black)
    cylinder('Bumper sensor', (x*.59, .73, .972), .075, .04, cyan, axis=2, sides=16)
cylinder('Instrument mast', (-.43, 1.15, .35), .079, .57, steel, axis=1, sides=20)
cylinder('Mast swivel', (-.43, 1.46, .35), .13, .073, orange, axis=1)
box('Sensor turret • ceramic housing', (-.43, 1.59, .35), (.53, .26, .29), cream_white)
cylinder('Main camera bezel', (-.44, 1.59, .52), .118, .082, black, axis=2)
cylinder('Main camera lens', (-.44, 1.59, .575), .086, .031, cyan, axis=2)
cylinder('Antenna base', (.53, .95, -.67), .11, .07, orange, axis=1)
cylinder('Whip antenna', (.53, 1.26, -.67), .018, .6, steel, axis=1, sides=12)
cylinder('Antenna cap', (.53, 1.57, -.67), .041, .056, orange, axis=1, sides=12)

# Reparent the whole rover under an explicit translation to exercise node traversal.
nodes.append(dict(name='ORBIT rover', children=list(range(len(nodes))), translation=[0, 0, 0]))
doc = dict(asset=dict(version='2.0', generator='SpatialUI original rover fixture'), scene=0,
           scenes=[dict(nodes=[len(nodes)-1])], nodes=nodes, meshes=meshes, materials=materials,
           images=[dict(bufferView=iv, mimeType='image/png')], textures=[dict(source=0)],
           buffers=[dict(byteLength=len(blob))], bufferViews=views, accessors=accessors)
manifest = json.dumps(doc, separators=(',', ':')).encode()
manifest += b' '*(-len(manifest) % 4)
blob.extend(bytes(-len(blob) % 4))
payload = struct.pack('<I4s', len(manifest), b'JSON')+manifest+struct.pack('<I4s', len(blob), b'BIN\0')+blob
out = Path(sys.argv[1] if len(sys.argv)>1 else 'examples/assets/orbit-rover.glb')
out.write_bytes(struct.pack('<4sII', b'glTF', 2, 12+len(payload))+payload)
print(out)
