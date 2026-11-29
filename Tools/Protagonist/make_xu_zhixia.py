"""Build the NightSchool protagonist and in-place locomotion clips as a GLB."""

import json
import struct
import sys
from collections import defaultdict
from math import cos, copysign, radians, sin, sqrt, tau
from pathlib import Path


FABRICS = {
    'NS_UniformNavy': ((.028, .050, .079), .86),
    'NS_UniformShoulder': ((.143, .209, .258), .84),
    'NS_UniformPiping': ((.066, .095, .109), .86),
    'NS_UniformRibbing': ((.021, .035, .055), .9),
    'NS_UniformTrousers': ((.025, .035, .052), .89),
    'NS_UniformShoes': ((.035, .041, .043), .76),
    'NS_UniformSoles': ((.13, .14, .13), .93),
    'NS_UniformBag': ((.085, .096, .095), .9),
    'NS_UniformWebbing': ((.045, .054, .055), .91),
    'NS_UniformZip': ((.105, .116, .112), .63),
    'NS_UniformSkin': ((.40, .269, .205), .73),
    'NS_UniformHair': ((.018, .017, .016), .69),
    'NS_UniformFrames': ((.012, .017, .021), .5),
    'NS_UniformBook': ((.16, .049, .033), .85),
}

BONES = {
    'root': (None, (0, 0, 0)),
    'pelvis': ('root', (0, 0, 86)),
    'spine': ('pelvis', (0, 0, 106)),
    'head': ('spine', (0, 0, 146)),
}
for side, sign in [('l', -1), ('r', 1)]:
    BONES[f'arm_{side}'] = ('spine', (0, sign * 16, 134))
    BONES[f'forearm_{side}'] = (f'arm_{side}', (0, sign * 21, 111))
    BONES[f'thigh_{side}'] = ('pelvis', (0, sign * 7, 86))
    BONES[f'shin_{side}'] = (f'thigh_{side}', (1, sign * 8, 47))
    BONES[f'foot_{side}'] = (f'shin_{side}', (-1, sign * 8, 9))

GEOMETRY = defaultdict(list)


def normalized(p):
    length = sqrt(sum(value * value for value in p)) or 1
    return tuple(value / length for value in p)


def loft(fabric, rings, joints, sides=18, roundness=1, shape=None, panel=None):
    positions, triangles, influences, uvs = [], [], [], []
    for row, ((x, y, z, rx, ry), weights) in enumerate(zip(rings, joints, strict=True)):
        for i in range(sides):
            angle = tau * i / sides
            c, s = cos(angle), sin(angle)
            point = (x + rx * copysign(abs(c)**roundness, c), y + ry * copysign(abs(s)**roundness, s), z)
            positions.append(shape(point, angle, row / (len(rings) - 1)) if shape else point)
            influences.append(weights)
            uvs.append((i / sides, row / (len(rings) - 1)))
    for row in range(len(rings) - 1):
        for i in range(sides):
            a, b = row * sides + i, row * sides + (i + 1) % sides
            triangles.extend(((a, b, b+sides), (a, b+sides, a+sides)))
    for row, reverse in ((0, True), (len(rings)-1, False)):
        x, y, z, _, _ = rings[row]
        center = len(positions)
        positions.append((x, y, z))
        influences.append(joints[row])
        uvs.append((.5, float(not reverse)))
        edge = list(range(row * sides, (row + 1) * sides))
        if reverse:
            edge.reverse()
        triangles.extend((center, a, edge[(i + 1) % sides]) for i, a in enumerate(edge))
    normals = [[0.0, 0.0, 0.0] for _ in positions]
    for a, b, c in triangles:
        u = [positions[b][i] - positions[a][i] for i in range(3)]
        v = [positions[c][i] - positions[a][i] for i in range(3)]
        n = (u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0])
        for vertex in (a, b, c):
            for i, value in enumerate(n):
                normals[vertex][i] += value
    normals = [normalized(v) for v in normals]
    by_material = defaultdict(list)
    for triangle in triangles:
        center = tuple(sum(positions[i][axis] for i in triangle) / 3 for axis in range(3))
        by_material[panel(center) if panel else fabric].append(triangle)
    for material, faces in by_material.items():
        GEOMETRY[f'NS_Uniform{material}'].append((positions, normals, faces, influences, uvs))


def rigid(fabric, joint, rings, sides=18, roundness=1, shape=None):
    loft(fabric, rings, [((joint, 1.),)] * len(rings), sides, roundness, shape=shape)


def edge(fabric, joint, points, depth, width):
    """A small sewn edge or strap following a path in the bag's rear plane."""
    vertices, normals, indices, uvs = [], [], [], []
    sides = 8
    for row, (x, y, z) in enumerate(points):
        start = points[max(row - 1, 0)]
        finish = points[min(row + 1, len(points) - 1)]
        _, dy, dz = normalized((0, finish[1] - start[1], finish[2] - start[2]))
        for i in range(sides):
            angle = tau * i / sides
            c, s = cos(angle), sin(angle)
            vertices.append((x + c * depth, y + dz * s * width, z - dy * s * width))
            normals.append((c, dz * s, -dy * s))
            uvs.append((i / sides, row / (len(points) - 1)))
    for row in range(len(points) - 1):
        for col in range(sides):
            a = row * sides + col
            b = row * sides + (col + 1) % sides
            indices.extend(((a, b, b + sides), (a, b + sides, a + sides)))
    GEOMETRY[f'NS_Uniform{fabric}'].append((vertices, normals, indices, [((joint, 1.),)] * len(vertices), uvs))


def wrinkles(strength):
    def shape(point, angle, height):
        x, y, z = point
        folds = sin(1.04 * z + 2.8 * sin(2 * angle)) + .45 * sin(1.86 * z - 3 * angle)
        weight = strength * sin(height * tau / 2) ** .55 * folds
        return x + cos(angle) * weight, y + sin(angle) * weight, z + .28 * weight
    return shape


def hair_shape(point, angle, height):
    x, y, z = point
    hairline = (1 - height) ** 2 * (3.0 * cos(angle) + .85 * sin(2 * angle))
    texture = sin(tau * height / 2) ** .53 * (
        .16 * sin(5 * angle + 1.8 * height) + .20 * sin(17 * angle + 2.1 * height) + .08 * sin(29 * angle))
    return x + texture * cos(angle), y + texture * sin(angle), z + hairline + .8 * texture


def canvas_shape(point, angle, height):
    x, y, z = point
    edge = sin(height * tau / 2)
    rear = max(0.0, -cos(angle))
    crease = .42 * sin(8.0 * angle + 14.0 * height) + .22 * sin(13.0 * angle - 18.0 * height)
    return x - rear * edge * (.78 + crease), y + .36 * edge * sin(5.0 * height), z + .45 * edge * sin(angle)


def build_outfit():
    torso = [(0,0,85,8,13),(-.3,0,89,9.8,15.5),(-.7,0,94,10.8,15.4),
          (-.8,0,102,10.5,14.7),(-.8,0,110,10.4,14.7),(-1.0,0,117,10.8,15.8),(-.7,0,124,11.1,16.4),
          (-.7,0,130,10.7,17.5),(-.6,0,133.3,10.25,18.1),(-.5,0,136,9.65,17.8),
          (-.4,0,138.4,8.55,15.25),(-.25,0,140.3,7.24,12.1),(0,0,143,5.6,7.3)]
    loft('Navy', torso, [(('pelvis', .62), ('spine', .38)), (('pelvis', .39), ('spine', .61))] +
         [(('spine', 1.),)] * (len(torso) - 2), 44, .94, wrinkles(.48))
    rigid('Ribbing', 'spine', [(0,0,85,8.2,13.4),(-.2,0,87,9.6,15.0),(-.3,0,90,10.0,15.5)], 28, .86)
    rigid('Ribbing', 'spine', [(0,0,141.4,6.18,7.65),(.1,0,143.2,5.75,7.10),
          (.24,0,144.8,5.43,6.47),(.35,0,146.3,4.97,5.92)], 36, .96)
    rigid('Zip', 'spine', [(9.6,0,89,.4,.3),(9.9,0,107,.45,.28),(10.7,0,125,.42,.28),(8.5,0,137,.42,.28),(5.6,0,145,.34,.28)], 10)
    rigid('Bag', 'spine', [(-12,0,92,2.9,7.3),(-13.8,0,93.4,4.8,10.3),(-14.7,0,96,6.9,12.15),
          (-15.0,0,100,7.8,13.1),(-15.1,0,105,7.9,13.4),(-15.0,0,110,7.85,13.45),
          (-14.8,0,115,7.7,13.4),(-14.5,0,119,7.1,13.05),(-14.0,0,123,6.6,12.5),
          (-12.7,0,129,5.2,10.9),(-12.15,0,131.2,4.65,9.9),(-11.8,0,133,3.9,8.2),
          (-11.6,0,134,2.7,5.85)], 52, .87, canvas_shape)
    rigid('Bag', 'spine', [(-21.3,0,95,2.45,8.6),(-22.1,0,96.5,2.7,9.78),(-22.45,0,99,3.0,10.65),
          (-22.4,0,102,3.2,10.9),(-22.05,0,105.2,3.12,10.91),(-21.95,0,107.7,3.04,10.3),
          (-21.5,0,110.0,2.4,9.2)], 44, .81, wrinkles(.20))
    edge('Webbing', 'spine', [(-23.5,-9.6,108.0),(-24.65,-6.9,109.1),(-25.1,-3.2,109.7),(-25.2,0,109.9),
         (-25.0,3.8,109.6),(-24.5,8.0,108.8),(-23.4,9.9,107.6)], .34, .48)
    edge('Zip', 'spine', [(-24.4,-7.6,109),(-25.2,-4,109.5),(-25.6,0,109.8),(-25.3,4.8,109.5),(-24.2,8.6,108.5)], .18, .17)
    edge('Zip', 'spine', [(-24.9,-7.8,108.8),(-25.3,-7.9,107.6),(-25.1,-8.2,106.1)], .38, .26)
    edge('Piping', 'spine', [(-16.3,-12.1,105),(-18.6,-12.5,116),(-18.8,-10.7,124),(-17.9,-7.1,129.2),
         (-17.6,-3.3,131.1),(-17.4,0,131.4),(-17.6,3.3,131.1),(-17.9,7.1,129.2),
         (-18.8,10.7,124),(-18.6,12.5,116),(-16.3,12.1,105)], .35, .28)
    edge('Webbing', 'spine', [(-13.5,-3.2,132.0),(-13.1,-2.2,136.3),(-13.1,0,137.2),(-13.1,2.2,136.3),(-13.5,3.2,132.0)], .56, .63)
    rigid('Skin', 'head', [(0,0,144,4.5,5),(0,0,148,4.8,5.3),(.6,0,153,4.4,5)], 20)
    rigid('Skin', 'head', [(3.2,0,148.4,3.8,3.8),(2.3,0,150,6,5.2),(1.8,0,154,7.25,6.9),(1,0,159,8.1,7.4),(.45,0,165,7.7,7.2),(0,0,169,6.1,5.85),(-.6,0,172,3.65,3.6),(-.8,0,174,.5,.55)], 28, .9)
    rigid('Hair', 'head', [(-1.3,0,157,6.6,6.8),(-1.5,0,159.6,7.5,7.5),(-1.45,0,162.4,8.12,7.95),
          (-1.27,-.08,165.3,8.54,8.10),(-1.15,-.24,168.1,8.44,7.94),(-1.4,-.40,170.5,8.10,7.28),
          (-2.1,-.62,172.8,7.32,6.74),(-2.25,-.8,174.35,6.39,5.94),
          (-2.55,-.86,175.68,4.8,4.5),(-2.78,-1.05,176.38,3.2,3.19),(-2.85,-1.16,176.8,.65,.65)],
          56, .95, hair_shape)
    for side, sign in [('l', -1), ('r', 1)]:
        arm, forearm = f'arm_{side}', f'forearm_{side}'
        thigh, shin, foot = f'thigh_{side}', f'shin_{side}', f'foot_{side}'
        upper, lower = ((arm, 1.),), ((forearm, 1.),)
        elbow = ((arm, .45), (forearm, .55))
        shoulder_joint = ((arm, .56), ('spine', .44))
        shoulder_cap = ((arm, .28), ('spine', .72))
        y = sign
        def shoulder(point):
            x, across, z = point
            return 'Shoulder' if 124 < z and y * across >= 14.8 and z > 130.0 + .58 * x - .83 * (y * across - 18.0) else 'Navy'
        loft('Navy', [(4,y*20.5,87,3.6,3.4),(3.55,y*21.0,91,4.2,3.9),(3.0,y*21.25,95,4.22,3.83),
             (2.1,y*21.4,102,4.45,4.05),(.7,y*21.2,107,4.60,4.3),(0,y*20.9,112,4.85,4.56),
             (-.5,y*20.7,118,5.02,4.64),(-.6,y*20.15,124,5.57,5.05),(-.7,y*19.45,129,5.57,5.2),
             (-.68,y*18.5,132,5.48,5.20),(-.57,y*17.65,135,5.14,4.94),
             (-.44,y*16.8,137.35,4.57,4.28),(-.15,y*15.8,139,3.35,3.54)],
             [lower]*4 + [elbow]*2 + [upper]*4 + [shoulder_joint]*2 + [shoulder_cap], 40, shape=wrinkles(.39), panel=shoulder)
        rigid('Ribbing', forearm, [(4.5,y*20.3,86.0,3.55,3.4),(4,y*20.6,90,3.9,3.55)], 16)
        rigid('Skin', forearm, [(5.25,y*20.1,81.1,1.5,2.13),(5.03,y*20.25,82.65,2.4,2.75),
              (4.66,y*20.45,85,2.84,2.77),(4.11,y*20.55,88,2.46,2.40)], 26, .92)
        for finger in range(4):
            x = 3.65 + finger * 1.14
            breadth = y * (20.65 + .16 * finger)
            bottom = 78.2 + .35 * abs(finger - 1)
            rigid('Skin', forearm, [(x + .23, breadth - y * .25, bottom, .27, .30),
                  (x + .18, breadth - y * .06, bottom + .55, .49, .54),
                  (x, breadth, 81.7, .55, .60), (x, breadth, 83.4, .55, .62)], 12)
        rigid('Skin', forearm, [(5.4,y*18.5,82.0,1.8,.75),(6.2,y*18.3,84.2,2.4,.90),(5.7,y*19.2,86.6,1.45,.72)], 12)
        edge('Webbing', 'spine', [(-22.0,y*9.4,98),(-16.8,y*11.6,107),(-13.4,y*12.95,114),(-12.9,y*12.6,124),
             (-10.2,y*11.9,134),(-5.0,y*10.2,140),(1.7,y*10.8,141.0),(6.1,y*11.25,138.0),
             (8.4,y*11.8,131.5),(9.15,y*11.65,121),(8.6,y*11,109),(7.7,y*11.2,100)], .72, 2.07)
        loft('Trousers', [(-.5,y*8,6.8,4.25,4.2),(-.8,y*8,9.7,5.3,4.68),(-.9,y*8,14.4,5.12,4.56),
             (-1.1,y*8,24,5.35,4.84),(-.3,y*8,35,5.57,5.15),(.85,y*8,44.3,6.22,5.51),(1.2,y*8,49,6.63,5.59),
             (.45,y*7.7,57,6.94,6.04),(-.3,y*7.4,68,7.39,6.45),(-.2,y*6.85,82,8.05,7.24),
             (-.3,y*6.1,91,8.55,7.1)],
             [((shin,1.),)]*5 + [((shin,.66),(thigh,.34)),((shin,.35),(thigh,.65))] +
             [((thigh,1.),)]*3 + [((thigh,.5),('pelvis',.5))], 28, .92, wrinkles(.42))
        rigid('Shoes', foot, [(2.7,y*8,1,11.5,5.3),(3.1,y*8,4,12.3,5.4),(2.4,y*8,6.8,10.5,5.1),(-.9,y*8,10.2,6.3,4.5)], 20, .57)
        rigid('Soles', foot, [(3,y*8,.35,12,5.36),(3,y*8,1.45,12.5,5.55),(3,y*8,2.7,12.5,5.55)], 20, .56)
        rigid('Skin', 'head', [(0,y*7.05,154.8,1.1,.85),(0,y*7.4,157,1.65,1.25),(0,y*7.45,159.2,1.75,1.32),(-.2,y*7.1,161.6,1.3,.9)], 12)
        rigid('Frames', 'head', [(2.2,y*7.3,159.6,4.65,.38),(2.8,y*7.4,160.25,4.85,.36)], 14, .70)
    rigid('Frames', 'head', [(7.8,0,159.7,.37,6.4),(8.0,0,160.4,.43,6.4)], 20, .78)
    rigid('Book', 'forearm_r', [(8,21.6,77.5,4.6,1.2),(8.4,21.6,88.2,4.65,1.2)], 16, .21)


def gltf_axis(p, factor=1):
    return tuple(p[i] * factor for i in (0, 2, 1))


def quaternion(x_angle, y_angle, z_angle=0):
    rx, ry, rz = [radians(value) / 2 for value in (x_angle, y_angle, z_angle)]
    x = sin(rx)*cos(ry)*cos(rz) - cos(rx)*sin(ry)*sin(rz)
    y = cos(rx)*sin(ry)*cos(rz) + sin(rx)*cos(ry)*sin(rz)
    z = cos(rx)*cos(ry)*sin(rz) - sin(rx)*sin(ry)*cos(rz)
    w = cos(rx)*cos(ry)*cos(rz) + sin(rx)*sin(ry)*sin(rz)
    return -x, -z, -y, w


class Export:
    def __init__(self):
        self.binary = bytearray()
        self.doc = {'asset': {'version': '2.0', 'generator': 'NightSchool character builder'},
                    'scene': 0, 'scenes': [{'nodes': [0, 1]}], 'accessors': [], 'bufferViews': [],
                    'nodes': [{'name': 'SK_XuZhixia', 'mesh': 0, 'skin': 0}], 'materials': [], 'animations': []}

    def data(self, values, kind='SCALAR', code='f', bounds=False):
        if len(self.binary) % 4:
            self.binary.extend(bytes(4 - len(self.binary) % 4))
        offset = len(self.binary)
        size = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[kind]
        for value in values:
            self.binary.extend(struct.pack('<' + str(size) + code, *value))
        view = len(self.doc['bufferViews'])
        self.doc['bufferViews'].append({'buffer': 0, 'byteOffset': offset, 'byteLength': len(self.binary)-offset})
        accessor = {'bufferView': view, 'componentType': {'f':5126, 'H':5123}[code], 'count': len(values), 'type': kind}
        if bounds:
            accessor['min'] = list(map(min, zip(*values)))
            accessor['max'] = list(map(max, zip(*values)))
        self.doc['accessors'].append(accessor)
        return len(self.doc['accessors']) - 1

    def mesh(self):
        primitives = []
        bone_index = {bone: i for i, bone in enumerate(BONES)}
        for fabric, parts in GEOMETRY.items():
            positions, normals, indices, joints, weights, uvs = [], [], [], [], [], []
            for points, directions, triangles, skin, uv in parts:
                offset = len(positions)
                positions.extend(gltf_axis(p, .01) for p in points)
                normals.extend(gltf_axis(n) for n in directions)
                uvs.extend(uv)
                indices.extend((offset + i,) for a, b, c in triangles for i in (a, c, b))
                for vertex in skin:
                    js = [bone_index[j] for j, _ in vertex]
                    ws = [w for _, w in vertex]
                    joints.append(tuple(js + [0] * (4-len(js))))
                    weights.append(tuple(ws + [0] * (4-len(ws))))
            attributes = {'POSITION': self.data(positions, 'VEC3', bounds=True), 'NORMAL': self.data(normals, 'VEC3'),
                          'TEXCOORD_0': self.data(uvs, 'VEC2'), 'JOINTS_0': self.data(joints, 'VEC4', 'H'),
                          'WEIGHTS_0': self.data(weights, 'VEC4')}
            material = len(self.doc['materials'])
            color, roughness = FABRICS[fabric]
            self.doc['materials'].append({'name': fabric, 'pbrMetallicRoughness': {'baseColorFactor': [*color, 1], 'metallicFactor': 0, 'roughnessFactor': roughness}})
            primitives.append({'attributes': attributes, 'indices': self.data(indices, code='H'), 'material': material})
        self.doc['meshes'] = [{'name': 'SK_XuZhixia', 'primitives': primitives}]

    def skeleton(self):
        matrices = []
        self.joint_nodes = {name: i+1 for i, name in enumerate(BONES)}
        for name, (parent, abs_position) in BONES.items():
            parent_pos = BONES[parent][1] if parent else (0, 0, 0)
            local = [a-b for a,b in zip(abs_position, parent_pos)]
            children = [self.joint_nodes[child] for child, (bone, _) in BONES.items() if bone == name]
            node = {'name': name, 'translation': gltf_axis(local, .01)}
            if children:
                node['children'] = children
            self.doc['nodes'].append(node)
            x, y, z = gltf_axis(abs_position, -.01)
            matrices.append((1,0,0,0, 0,1,0,0, 0,0,1,0, x,y,z,1))
        self.doc['skins'] = [{'name': 'XuZhixiaRig', 'skeleton': 1, 'joints': list(self.joint_nodes.values()), 'inverseBindMatrices': self.data(matrices, 'MAT4')}]

    def clip(self, name, length, stride, crouch=0):
        frame_count = round(length*30)
        times = [i/30 for i in range(frame_count+1)]
        clock = self.data([(t,) for t in times], bounds=True)
        motion = defaultdict(list)
        for i in range(frame_count+1):
            phase = tau*i/frame_count
            step = sin(phase)
            lift = stride * sin(2*phase)**2
            hip_y = -.5 * stride * cos(phase)
            hip_height = 86 - 20*crouch + .8*lift
            motion['pelvis', 'translation'].append(gltf_axis((0, hip_y, hip_height), .01))
            motion['spine', 'rotation'].append(quaternion(1.3*step*stride, 4.3*stride + 22*crouch, 2.7*step*stride))
            motion['head', 'rotation'].append(quaternion(-.8*step, -2*stride - 15*crouch, -1.3*step*stride))
            for side, sign in [('l', -1), ('r', 1)]:
                swing = sign*step
                motion[f'arm_{side}', 'rotation'].append(quaternion(-3*sign, 14*stride*swing - 4*crouch, 1.5*sign))
                motion[f'forearm_{side}', 'rotation'].append(quaternion(0, -6 - 13*stride*max(0, swing) - 13*crouch))
                motion[f'thigh_{side}', 'rotation'].append(quaternion(0, -26*crouch - 24*stride*swing))
                motion[f'shin_{side}', 'rotation'].append(quaternion(0, 52*crouch + 37*stride*max(0, swing)))
                motion[f'foot_{side}', 'rotation'].append(quaternion(0, -26*crouch + 8*stride*swing))
        animation = {'name': name, 'channels': [], 'samplers': []}
        for (joint, path), values in motion.items():
            index = self.data(values, 'VEC3' if path == 'translation' else 'VEC4')
            animation['channels'].append({'sampler': len(animation['samplers']), 'target': {'node': self.joint_nodes[joint], 'path': path}})
            animation['samplers'].append({'input': clock, 'output': index, 'interpolation': 'LINEAR'})
        self.doc['animations'].append(animation)

    def save(self, destination):
        self.binary.extend(bytes((-len(self.binary)) % 4))
        self.doc['buffers'] = [{'byteLength': len(self.binary)}]
        header = json.dumps(self.doc, separators=(',', ':')).encode()
        header += b' ' * ((-len(header)) % 4)
        length = 28 + len(header) + len(self.binary)
        destination.write_bytes(struct.pack('<4sII', b'glTF', 2, length) +
                                struct.pack('<I4s', len(header), b'JSON') + header +
                                struct.pack('<I4s', len(self.binary), b'BIN\0') + self.binary)


if __name__ == '__main__':
    build_outfit()
    scene = Export()
    scene.mesh()
    scene.skeleton()
    scene.clip('NS_Idle', 2.0, 0)
    scene.clip('NS_Walk', 1.0, 1.0)
    scene.clip('NS_Run', .67, 1.45)
    scene.clip('NS_CrouchIdle', 2.0, 0, 1)
    scene.clip('NS_CrouchWalk', 1.2, .56, 1)
    scene.save(Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).with_name('SK_XuZhixia.glb'))
