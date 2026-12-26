# The scenery of the eight leaders' fights. Original designs, made in Blender only from the shapes below.
#   blender -b -P tools/leaders.py -- "$PWD/assets"          all of them, and a picture in shots/leaders.png
#   blender -b -P tools/leaders.py -- "$PWD/assets" lead_coil lead_bloom     only these
# A colour above 1 shines by itself in the engine. One unit is one square; the hero is 1.2 units high.
import bpy, bmesh, math, os, random, struct, sys
from mathutils import Matrix, Vector, noise
from mathutils.bvhtree import BVHTree

ARGS = sys.argv[sys.argv.index('--') + 1:]
OUT, ONLY = ARGS[0], {n if n.startswith('lead_') else 'lead_' + n for n in ARGS[1:]}
TAU = math.tau


def mix(a, b, t):
    t = max(0.0, min(1.0, t))
    return tuple(a[i] * (1 - t) + b[i] * t for i in range(3))


def turn(x=0, y=0, z=0):
    return Matrix.Rotation(z, 4, 'Z') @ Matrix.Rotation(y, 4, 'Y') @ Matrix.Rotation(x, 4, 'X')


class Model:
    """Triangles with a colour at every corner. Shade in the corners is worked out once, in done()."""

    def __init__(self):
        self.tris = []

    def add(self, bm, colour, at=Matrix()):
        bmesh.ops.triangulate(bm, faces=bm.faces[:])
        bm.normal_update()
        turned = at.to_3x3().inverted_safe().transposed()
        for f in bm.faces:
            n = (turned @ f.normal).normalized()
            self.tris.append([(at @ v.co, n, colour(at @ v.co, n)) for v in f.verts])
        bm.free()
        return self

    def solid(self, colour, rough=0.14):
        """light from above, a little unevenness, the way the drawings of the game are shaded"""
        dark = tuple(c * 0.58 for c in colour)
        return lambda p, n: mix(dark, colour, 0.55 + 0.45 * n.z + rough * noise.noise(p * 6))

    def box(self, at, size, colour, bevel=0.03, rot=None):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1)
        for v in bm.verts:
            v.co = Vector(v.co[i] * size[i] for i in range(3))
        if bevel:
            bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bevel, segments=1, affect='EDGES', profile=0.5)
        return self.add(bm, colour if callable(colour) else self.solid(colour), Matrix.Translation(at) @ (rot or Matrix()))

    def lathe(self, rows, colour, seg=16, at=(0, 0, 0), rot=None, wave=None):
        """a shape turned on a wheel: rows of (radius, height)"""
        bm = bmesh.new()
        rings = []
        for r, z in rows:
            ring = []
            for i in range(seg):
                a = TAU * i / seg
                k = wave(a, z) if wave else 1
                ring.append(bm.verts.new((math.cos(a) * r * k, math.sin(a) * r * k, z)))
            rings.append(ring)
        for a, b in zip(rings, rings[1:]):
            for i in range(seg):
                bm.faces.new((a[i], a[(i + 1) % seg], b[(i + 1) % seg], b[i]))
        for ring, up in ((rings[0], False), (rings[-1], True)):
            if rows[0 if not up else -1][0] > 1e-4:
                bm.faces.new(ring if up else ring[::-1])
        bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        return self.add(bm, colour if callable(colour) else self.solid(colour), Matrix.Translation(at) @ (rot or Matrix()))

    def tube(self, path, radius, colour, seg=6, closed=False):
        """a round thing along a line; radius may change along it"""
        bm = bmesh.new()
        path = [Vector(p) for p in path]
        n = len(path)
        rings = []
        for i, p in enumerate(path):
            ahead = path[(i + 1) % n] if closed or i < n - 1 else p
            back = path[i - 1] if closed or i else p
            d = (ahead - back).normalized()
            side = d.cross(Vector((0, 0, 1)) if abs(d.z) < 0.9 else Vector((1, 0, 0))).normalized()
            up = side.cross(d)
            r = radius(i / max(1, n - 1)) if callable(radius) else radius
            rings.append([bm.verts.new(p + (side * math.cos(TAU * k / seg) + up * math.sin(TAU * k / seg)) * r) for k in range(seg)])
        for i in range(n if closed else n - 1):
            a, b = rings[i], rings[(i + 1) % n]
            for k in range(seg):
                bm.faces.new((a[k], a[(k + 1) % seg], b[(k + 1) % seg], b[k]))
        if not closed:
            bm.faces.new(rings[0][::-1])
            bm.faces.new(rings[-1])
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        return self.add(bm, colour if callable(colour) else self.solid(colour))

    def stone(self, at, size, colour, seed=0, rough=0.3, sub=2, rot=None, cut=0.0):
        """a rock: a ball beaten flat on a few sides"""
        bm = bmesh.new()
        bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=1)
        rnd = random.Random(seed)
        planes = [(Vector((rnd.gauss(0, 1), rnd.gauss(0, 1), rnd.gauss(0, 0.7))).normalized(), rnd.uniform(0.62, 0.86)) for _ in range(9)]
        for v in bm.verts:
            k = 1 + rough * noise.noise(v.co * 1.7 + Vector((seed * 7.1, seed * 3.3, seed)))
            c = v.co * k
            for n, d in planes:
                over = c.dot(n) - d
                if over > 0:
                    c -= n * over
            v.co = Vector((c.x * size[0], c.y * size[1], max(c.z, -1 + cut) * size[2]))
        return self.add(bm, colour if callable(colour) else self.solid(colour, 0.2), Matrix.Translation(at) @ (rot or Matrix()))

    def prism(self, at, radius, height, colour, seg=6, tip=0.0, rot=None, taper=1.0):
        rows = [(radius, 0), (radius * taper, height - tip)] + ([(0.0, height)] if tip else [])
        return self.lathe(rows, colour, seg, at, rot)

    def join(self, other, at=Matrix()):
        turned = at.to_3x3().inverted_safe().transposed()
        for t in other.tris:
            self.tris.append([(at @ p, (turned @ n).normalized(), c) for p, n, c in t])
        return self

    def done(self, strength=0.62, reach=0.7):
        """darker where little light reaches: in joints, under edges, at the foot"""
        tree = BVHTree.FromPolygons([p for t in self.tris for p, _, _ in t], [(i * 3, i * 3 + 1, i * 3 + 2) for i in range(len(self.tris))])
        rays = []
        for i in range(24):
            z = 0.12 + 0.88 * (i + 0.5) / 24
            a = i * 2.39996
            rays.append(Vector((math.cos(a) * math.sqrt(1 - z * z), math.sin(a) * math.sqrt(1 - z * z), z)))
        seen = {}
        for t in self.tris:
            for i, (p, n, c) in enumerate(t):
                if max(c) > 1.2:
                    continue
                key = (round(p.x, 3), round(p.y, 3), round(p.z, 3), round(n.x, 1), round(n.y, 1), round(n.z, 1))
                if key not in seen:
                    q = n.to_track_quat('Z', 'Y')
                    middle = sum((v[0] for v in t), Vector()) / 3
                    start = p + (middle - p) * 0.06 + n * 0.012
                    hit = 0.0
                    for r in rays:
                        d = q @ r
                        where = tree.ray_cast(start, d, reach)
                        if where[0] is not None:
                            hit += 1 - where[3] / reach
                        elif d.z < -0.05 and start.z > 0 and -start.z / d.z < reach:
                            hit += 0.7 * (1 + start.z / d.z / reach)
                    seen[key] = 1 - strength * hit / len(rays)
                t[i] = (p, n, tuple(k * seen[key] for k in c))
        return self

    def save(self, name):
        with open(os.path.join(OUT, name + '.mesh'), 'wb') as f:
            f.write(struct.pack('<I', len(self.tris) * 3))
            for t in self.tris:
                for p, n, c in t:
                    f.write(struct.pack('<9f', p.x, p.z, -p.y, n.x, n.z, -n.y, *c))   # the engine's y points up
        print(name, len(self.tris), 'triangles')


MAKE = {}


def model(f):
    MAKE['lead_' + f.__name__] = f
    return f


# ---------- 1, rock: layered needles, a slab with a snail of long ago, amber ----------
ROCK, ROCK2, SAND = (0.62, 0.54, 0.47), (0.47, 0.40, 0.37), (0.78, 0.66, 0.50)
AMBER = (1.75, 0.92, 0.20)


def needle(seed, height, lean):
    m, rnd = Model(), random.Random(seed)
    z, r = 0.0, 0.62
    while z < height:
        h = rnd.uniform(0.24, 0.46)
        k = 1 - 0.62 * (z / height) ** 1.3
        tint = mix(mix(ROCK, SAND, rnd.random() * 0.8), ROCK2, 0.7 if rnd.random() < 0.3 else 0)
        m.stone((lean * z + rnd.uniform(-0.05, 0.05), rnd.uniform(-0.05, 0.05), z + h * 0.45), (r * k * rnd.uniform(0.92, 1.12), r * k * 0.92, h * 0.80), tint, seed * 31 + int(z * 50), 0.22, 2, turn(z=rnd.uniform(0, 6)))
        z += h * 0.86
    for i in range(5):
        a = rnd.uniform(0, TAU)
        m.stone((math.cos(a) * 0.62, math.sin(a) * 0.55, 0.10), (rnd.uniform(0.14, 0.26),) * 2 + (0.16,), mix(ROCK, SAND, rnd.random()), seed + i * 7, 0.3, 1)
    return m


@model
def needle_0(): return needle(3, 2.9, 0.05)


@model
def needle_1(): return needle(8, 2.2, -0.08)


@model
def needle_2(): return needle(15, 1.5, 0.04)


@model
def fossil():
    m = Model().stone((0, 0.10, 0.95), (1.05, 0.30, 1.12), ROCK2, 5, 0.18, 3)
    path, k = [], 0
    while k < 150:   # the snail: a line that winds inwards, with ribs
        a = k * TAU / 44
        r = 0.68 * math.exp(-0.0105 * k)
        path.append((math.cos(a) * r, -0.20, 0.98 + math.sin(a) * r))
        k += 1
    m.tube(path, lambda u: 0.135 * math.exp(-0.0105 * 150 * u) * (1 + 0.16 * math.sin(u * 150 * 1.25)) + 0.012, (0.93, 0.80, 0.58), 7)
    m.stone((0, -0.24, 0.98), (0.085, 0.07, 0.085), (1.55, 0.85, 0.22), 2, 0.1, 1)
    for x, s in ((-0.86, 2), (0.80, 4), (0.2, 6)):
        m.stone((x, -0.12, 0.13), (0.30, 0.26, 0.20), ROCK, s, 0.3, 1)
    return m


@model
def amber():
    m, rnd = Model().stone((0, 0, 0.10), (0.42, 0.36, 0.18), ROCK2, 9, 0.3, 2), random.Random(6)
    for i in range(7):
        a = i * TAU / 7
        d = 0.0 if i == 0 else 0.16
        h = 0.78 if i == 0 else rnd.uniform(0.30, 0.52)
        lean = turn(y=0.0 if i == 0 else 0.45, z=a)
        m.prism((math.cos(a) * d, math.sin(a) * d, 0.08), 0.10 if i == 0 else 0.07, h, lambda p, n: mix((1.25, 0.52, 0.08), AMBER, 0.45 + 0.5 * n.z - 0.4 * n.x), 5, h * 0.35, lean)
    return m


# ---------- 2, water: a shell that pours, a column of water, a float for the lane ----------
FOAM, DEEP, SEA = (0.93, 0.98, 1.0), (0.20, 0.50, 0.86), (0.42, 0.74, 0.95)


@model
def shell():
    m = Model()
    ribs, bm = 11, bmesh.new()
    rows = []
    for j in range(8):   # an open fan with rounded ribs, hollow towards us
        v = j / 7
        row = []
        for i in range(ribs * 4 + 1):
            u = i / (ribs * 4) * 2 - 1
            a = u * 1.22
            rib = abs(math.sin((u * 0.5 + 0.5) * ribs * math.pi))
            r = 0.16 + v * (1.18 + 0.09 * rib)
            row.append(bm.verts.new((math.sin(a) * r, 0.50 * v * v - 0.10 * rib * v - 0.05, 0.42 + math.cos(a) * r)))
        rows.append(row)
    for a, b in zip(rows, rows[1:]):
        for i in range(len(a) - 1):
            bm.faces.new((a[i], a[i + 1], b[i + 1], b[i]))
    thick = bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=0.07)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])

    def paint(p, n):
        r = math.hypot(p.x, p.z - 0.42)
        band = 0.5 + 0.5 * math.sin(r * 13)
        return mix(mix((0.98, 0.60, 0.62), (1.0, 0.86, 0.82), band * 0.7 + 0.1), (0.99, 0.96, 0.92), (r - 1.0) * 3)
    m.add(bm, paint)
    m.lathe([(0.0, 0.0), (0.52, 0.0), (0.46, 0.16), (0.24, 0.26), (0.20, 0.42), (0.34, 0.52), (0.30, 0.56), (0.0, 0.52)], (0.86, 0.88, 0.93), 16, (0, -0.05, 0))
    m.stone((0, -0.16, 0.66), (0.17, 0.17, 0.17), (1.30, 1.42, 1.55), 1, 0.0, 2)
    return m


@model
def spout():
    """a column of water, one unit high to its crown: the engine stretches it"""
    m = Model()
    rows = [(0.42, 0), (0.29, 0.08), (0.21, 0.30), (0.19, 0.60), (0.24, 0.80), (0.40, 0.95), (0.54, 0.92), (0.60, 0.78), (0.50, 0.87), (0.26, 0.99), (0.0, 1.04)]

    def paint(p, n):
        stripe = 0.5 + 0.5 * math.sin(math.atan2(p.y, p.x) * 6 + p.z * 5)
        c = mix((0.30, 0.62, 0.92), (0.74, 0.92, 1.0), stripe)
        return mix(c, FOAM, max((p.z - 0.66) * 4, 1 - p.z * 6))
    m.lathe(rows, paint, 18, wave=lambda a, z: 1 + 0.07 * math.sin(a * 6 + z * 5))
    for i in range(12):
        a = i * TAU / 12
        m.stone((math.cos(a) * 0.40, math.sin(a) * 0.40, 0.02), (0.13, 0.13, 0.07), FOAM, i, 0.2, 1)
        m.stone((math.cos(a + 0.2) * 0.50, math.sin(a + 0.2) * 0.50, 0.74 + 0.05 * (i % 3)), (0.05, 0.05, 0.035), FOAM, i, 0.1, 1)
    return m


@model
def float():
    m = Model()
    for i in range(4):
        x = -0.375 + i * 0.25
        c = (0.93, 0.25, 0.24) if i % 2 else (0.97, 0.97, 0.98)
        m.lathe([(0.0, -0.11), (0.09, -0.10), (0.13, -0.05), (0.13, 0.05), (0.09, 0.10), (0.0, 0.11)], c, 10, (x, 0, 0), turn(y=math.pi / 2))
    return m


# ---------- 3, lightning: a tall coil, a bank of cells ----------
STEEL, COPPER, DARK, BELT = (0.68, 0.71, 0.79), (0.86, 0.47, 0.24), (0.26, 0.28, 0.35), (0.96, 0.78, 0.18)


@model
def coil():
    m = Model().box((0, 0, 0.14), (1.05, 1.05, 0.28), DARK, 0.06)
    for x in (-1, 1):
        for y in (-1, 1):
            m.lathe([(0.09, 0), (0.09, 0.05), (0.05, 0.07), (0.0, 0.07)], BELT, 8, (x * 0.38, y * 0.38, 0.28))
    m.lathe([(0.40, 0.28), (0.40, 0.40), (0.30, 0.46), (0.30, 0.52), (0.0, 0.52)], STEEL, 16)
    m.lathe([(0.41, 0.31), (0.41, 0.37)], lambda p, n: BELT if int(math.atan2(p.y, p.x) * 8 / math.pi + 20) % 2 else (0.13, 0.13, 0.16), 16)
    m.lathe([(0.17, 0.5), (0.15, 2.05), (0.0, 2.05)], (0.92, 0.90, 0.84), 12)
    for i in range(15):   # the winding
        r = 0.235 - 0.0035 * i
        z = 0.62 + i * 0.092
        m.tube([(math.cos(a * TAU / 14) * r, math.sin(a * TAU / 14) * r, z) for a in range(14)], 0.036, COPPER, 5, True)
    for z, R in ((2.12, 0.36), (2.27, 0.27)):
        m.tube([(math.cos(a * TAU / 18) * R, math.sin(a * TAU / 18) * R, z) for a in range(18)], 0.105, STEEL, 8, True)
    m.stone((0, 0, 2.44), (0.17, 0.17, 0.17), (2.0, 1.85, 0.75), 0, 0.0, 2)
    return m


@model
def cells():
    m = Model().box((0, 0, 0.08), (1.35, 0.62, 0.16), DARK, 0.04)
    for i in range(3):
        x = -0.42 + i * 0.42
        m.lathe([(0.17, 0.16), (0.18, 0.20), (0.18, 0.72), (0.15, 0.78), (0.07, 0.80), (0.07, 0.90), (0.0, 0.90)], STEEL if i % 2 else (0.80, 0.82, 0.88), 14, (x, 0, 0))
        m.lathe([(0.187, 0.30), (0.187, 0.42)], BELT, 14, (x, 0, 0))
        m.lathe([(0.187, 0.50), (0.187, 0.56)], (0.55, 1.75, 1.60), 14, (x, 0, 0))
    m.tube([(-0.42, 0, 0.88), (-0.21, 0, 1.03), (0, 0, 0.88), (0.21, 0, 1.03), (0.42, 0, 0.88)], 0.035, COPPER, 6)
    return m


# ---------- 4, grass: a flower that opens leaf by leaf, an arch of roses ----------
LEAF, LEAF2, PINK, ROSE = (0.30, 0.62, 0.28), (0.52, 0.78, 0.32), (0.99, 0.66, 0.76), (0.90, 0.30, 0.46)


def blade(length, width, bend, low, high, cup=0.25, cells=8):
    """a leaf that lies along x from the middle, hollow like a hand"""
    m, bm, rows = Model(), bmesh.new(), []
    across = (-1, -0.5, 0, 0.5, 1) if cells > 3 else (-1, 0, 1)   # small ones are seen from far
    for i in range(cells + 1):
        u = i / cells
        w = width * math.sin(math.pi * min(1, 0.10 + u * 0.90)) ** 0.75 * (1 if u < 1 else 0.05)
        rows.append([bm.verts.new((u * length, v * w, bend * u * u + cup * width * v * v * (1 - 0.4 * u))) for v in across])
    for a, b in zip(rows, rows[1:]):
        for i in range(len(across) - 1):
            bm.faces.new((a[i], b[i], b[i + 1], a[i + 1]))
    bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=0.035)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])

    def paint(p, n):
        vein = 1 - min(1, abs(p.y) / (0.10 * width))
        return mix(mix(low, high, p.x / length), low, 0.5 * vein)
    return m.add(bm, paint)


@model
def petal(): return blade(1.0, 0.34, 0.16, ROSE, (1.0, 0.86, 0.90), 0.5)


@model
def leaf(): return blade(1.0, 0.24, -0.10, LEAF, LEAF2, 0.35)


@model
def heart():
    m = Model().lathe([(0.0, 0.0), (0.26, 0.02), (0.30, 0.12), (0.20, 0.22), (0.0, 0.26)], (0.96, 0.76, 0.24), 16)
    for i in range(34):
        a, r = i * 2.39996, 0.045 * math.sqrt(i)
        m.stone((math.cos(a) * r, math.sin(a) * r, 0.25 - r * r * 1.3), (0.036,) * 3, (1.45, 1.05, 0.30) if i % 3 else (0.93, 0.58, 0.16), i, 0.0, 1)
    for i in range(10):
        a = i * TAU / 10
        m.tube([(0, 0, 0.2), (math.cos(a) * 0.20, math.sin(a) * 0.20, 0.36), (math.cos(a) * 0.32, math.sin(a) * 0.32, 0.44)], 0.012, (0.99, 0.92, 0.70), 4)
        m.stone((math.cos(a) * 0.32, math.sin(a) * 0.32, 0.45), (0.035,) * 3, (1.6, 1.2, 0.35), i, 0.0, 1)
    return m


def rose(m, at, size, colour, seed):
    rnd = random.Random(seed)
    for ring, (n, r, tilt) in enumerate(((5, 1.0, 0.25), (4, 0.7, 0.75), (3, 0.42, 1.2))):
        for i in range(n):
            a = i * TAU / n + ring * 0.6 + rnd.random() * 0.3
            m.join(blade(size * r, size * 0.52 * r, size * 0.12, mix(colour, (0.4, 0.05, 0.1), 0.25), mix(colour, (1, 1, 1), 0.35), 0.4, 3), Matrix.Translation(at) @ turn(z=a) @ turn(y=-tilt))


@model
def arch():
    """two climbing stems that meet above, four units wide"""
    m, rnd = Model(), random.Random(12)
    W, H = 1.9, 2.55
    at = lambda u: Vector((-math.cos(u * math.pi) * W, 0, math.sin(u * math.pi) ** 0.72 * H))
    for s in range(3):
        path = []
        for i in range(43):
            u = i / 42
            p = at(u)
            path.append(p + Vector((0.07 * math.sin(u * 34 + s * 2.1), 0.11 * math.cos(u * 34 + s * 2.1), 0.04 * math.sin(u * 23 + s))))
        m.tube(path, lambda u: 0.055 + 0.03 * abs(u - 0.5), (0.48, 0.33, 0.20), 5)
    for i in range(56):
        p = at(rnd.uniform(0.02, 0.98)) + Vector((rnd.uniform(-0.12, 0.12), rnd.uniform(-0.12, 0.10), rnd.uniform(-0.08, 0.10)))
        m.join(blade(rnd.uniform(0.20, 0.32), 0.085, -0.03, LEAF, LEAF2, 0.3, 3), Matrix.Translation(p) @ turn(rnd.uniform(-0.6, 0.6), rnd.uniform(-0.7, 0.5), rnd.uniform(0, TAU)))
    for i in range(13):
        p = at((i + 0.5) / 13) + Vector((rnd.uniform(-0.08, 0.08), -0.14, 0.05))
        m.join(roses(p, rnd.uniform(0.15, 0.21), [ROSE, PINK, (0.99, 0.95, 0.90)][i % 3], i))
    return m


def roses(at, size, colour, seed):
    m = Model()
    rose(m, (0, 0, 0), size, colour, seed)
    return Model().join(m, Matrix.Translation(at) @ turn(x=1.05))


# ---------- 5, poison: a lantern of stone, bamboo, a throwing star ----------
GREY, VIOLET = (0.60, 0.60, 0.64), (1.25, 0.42, 1.95)


@model
def lantern():
    m = Model().lathe([(0.42, 0), (0.42, 0.10), (0.30, 0.17), (0.0, 0.17)], GREY, 6)
    m.lathe([(0.15, 0.15), (0.12, 0.30), (0.12, 0.62), (0.17, 0.72), (0.0, 0.72)], GREY, 8)
    m.lathe([(0.18, 0.70), (0.35, 0.80), (0.35, 0.88), (0.0, 0.88)], GREY, 6)
    m.lathe([(0.15, 0.88), (0.15, 1.22)], VIOLET, 6)
    for i in range(6):
        a = (i + 0.5) * TAU / 6 - TAU / 12
        m.box((math.cos(a) * 0.235, math.sin(a) * 0.235, 1.05), (0.07, 0.07, 0.36), GREY, 0.012, turn(z=a))
    m.lathe([(0.26, 1.22), (0.56, 1.24), (0.55, 1.31), (0.30, 1.45), (0.12, 1.56), (0.0, 1.56)], mix(GREY, (0.30, 0.30, 0.36), 0.35), 6, wave=lambda a, z: 1 + 0.10 * max(0, math.cos(a * 6)) * (z < 1.35))
    m.lathe([(0.0, 1.54), (0.10, 1.58), (0.11, 1.68), (0.0, 1.80)], GREY, 8)
    m.stone((0.20, -0.12, 0.17), (0.16, 0.12, 0.05), (0.36, 0.55, 0.28), 3, 0.3, 1).stone((-0.25, 0.10, 1.38), (0.17, 0.14, 0.05), (0.36, 0.55, 0.28), 5, 0.3, 1)
    return m


@model
def bamboo():
    m, rnd = Model(), random.Random(21)
    for i in range(8):
        a, r = i * 2.4, 0.10 + 0.11 * math.sqrt(i)
        x, y, h = math.cos(a) * r, math.sin(a) * r * 0.7, rnd.uniform(1.7, 2.9)
        lean = Vector((rnd.uniform(-0.10, 0.10), rnd.uniform(-0.05, 0.05), 1))
        tint = mix((0.38, 0.60, 0.28), (0.66, 0.76, 0.36), rnd.random())
        rows, z = [], 0.0
        while z < h:   # joints
            rows += [(0.050, z), (0.043, z + 0.04), (0.043, z + 0.30), (0.054, z + 0.335)]
            z += 0.345
        skew = Matrix.Identity(4)
        skew[0][2], skew[1][2] = lean.x, lean.y
        bright = lambda p, n, t=tint: mix(mix(t, (0, 0, 0), 0.4), t, 0.6 + 0.4 * n.x - 0.3 * (abs((p.z % 0.345) - 0.01) < 0.03))
        m.lathe(rows, bright, 7, (x, y, 0), skew)
        for k in range(9):
            zz = rnd.uniform(h * 0.45, h * 1.0)
            p = Vector((x, y, 0)) + lean * zz
            m.join(blade(rnd.uniform(0.32, 0.5), 0.045, -0.12, (0.28, 0.52, 0.24), (0.58, 0.76, 0.34), 0.2, 3), Matrix.Translation(p) @ turn(0, rnd.uniform(-0.3, 0.6), rnd.uniform(0, TAU)))
    return m


@model
def star():
    bm, m = bmesh.new(), Model()
    rim = [bm.verts.new((math.cos(i * TAU / 16 + (0.22 if i % 4 == 0 else 0)) * r, math.sin(i * TAU / 16 + (0.22 if i % 4 == 0 else 0)) * r, 0)) for i in range(16) for r in [(1.0, 0.42, 0.30, 0.40)[i % 4]]]
    for z in (0.10, -0.10):
        hub = bm.verts.new((0, 0, z))
        for i in range(16):
            bm.faces.new((rim[i], rim[(i + 1) % 16], hub) if z > 0 else (rim[(i + 1) % 16], rim[i], hub))
    m.add(bm, lambda p, n: mix((0.22, 0.20, 0.30), (0.80, 0.80, 0.90), 0.30 + 0.75 * math.hypot(p.x, p.y) * (0.5 + 0.5 * n.x)))
    return m.lathe([(0.15, -0.12), (0.19, 0.0), (0.15, 0.12)], VIOLET, 10)


# ---------- 6, mind: rings that turn in each other, long crystals ----------
GOLD, LILAC = (0.95, 0.76, 0.36), (0.72, 0.52, 0.92)


@model
def ring():
    m, seg = Model(), 40
    for r, h, c in ((1.0, 0.13, GOLD), (0.93, 0.07, LILAC)):
        bm = bmesh.new()
        w = 0.055
        rows = [[bm.verts.new((math.cos(TAU * i / seg) * q, math.sin(TAU * i / seg) * q, z)) for q, z in ((r - w, -h / 2), (r + w, -h / 2), (r + w, h / 2), (r - w, h / 2))] for i in range(seg)]
        for i in range(seg):
            a, b = rows[i], rows[(i + 1) % seg]
            for k in range(4):
                bm.faces.new((a[k], b[k], b[(k + 1) % 4], a[(k + 1) % 4]))
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        m.add(bm, m.solid(c, 0.05))
    for i in range(20):   # signs that shine
        a = TAU * i / 20
        m.box((math.cos(a) * 1.057, math.sin(a) * 1.057, 0), (0.02, 0.10 if i % 5 else 0.18, 0.05 if i % 5 else 0.09), lambda p, n: (1.45, 0.55, 1.95), 0, turn(z=a))
    for i in range(4):
        a = TAU * i / 4
        m.stone((math.cos(a), math.sin(a), 0), (0.12, 0.12, 0.12), (1.0, 0.86, 0.50), i, 0.0, 1)
    return m


def gem(seg, r, h, low, high):
    return Model().lathe([(0, 0), (r, h * 0.36), (r, h * 0.52), (0, h)], lambda p, n: mix(low, high, 0.45 + 0.5 * n.x - 0.35 * n.y), seg)


@model
def gem_0(): return gem(6, 0.22, 1.10, (0.62, 0.20, 1.10), (1.55, 0.85, 1.95))


@model
def gem_1(): return gem(5, 0.15, 0.62, (0.20, 0.50, 1.10), (0.95, 1.50, 1.95))


# ---------- 7, fire: a small volcano, columns of basalt ----------
CRUST, HOT, HOTTER = (0.27, 0.21, 0.22), (1.35, 0.24, 0.03), (1.95, 0.72, 0.10)


@model
def volcano():
    m, bm, seg, rows = Model(), bmesh.new(), 44, []
    prof = [(1.30, 0), (1.12, 0.20), (0.90, 0.52), (0.66, 0.95), (0.47, 1.40), (0.38, 1.68), (0.30, 1.72), (0.25, 1.56), (0.0, 1.50)]
    streams = [0.4, 1.9, 3.3, 4.45, 5.5]

    def flow(a, z):   # how close to a stream of lava, 1: in it
        best = 0
        for i, s in enumerate(streams):
            c = s + 0.20 * math.sin(z * 5 + i * 2)
            d = abs((a - c + math.pi) % TAU - math.pi)
            best = max(best, 1 - d / (0.13 + 0.10 * (1.7 - z)))
        return best
    for r, z in prof:
        row = []
        for i in range(seg):
            a = TAU * i / seg
            k = 1 + 0.09 * noise.noise(Vector((math.cos(a) * 2, math.sin(a) * 2, z * 2.4))) + 0.05 * math.sin(a * 9 + z) - 0.09 * max(0, flow(a, z))
            row.append(bm.verts.new((math.cos(a) * r * k, math.sin(a) * r * k, z)) if r else None)
        rows.append(row)
    top = bm.verts.new((0, 0, prof[-1][1]))
    for a, b in zip(rows, rows[1:]):
        for i in range(seg):
            j = (i + 1) % seg
            bm.faces.new((a[i], a[j], top) if b[0] is None else (a[i], a[j], b[j], b[i]))
    bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=1)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])

    def paint(p, n):
        r, a = math.hypot(p.x, p.y), math.atan2(p.y, p.x) % TAU
        if r < 0.30 and p.z > 1.4:
            return HOTTER
        q = flow(a, p.z)
        if q > 0.45:
            return HOTTER
        if q > 0.12:
            return HOT
        return mix((0.13, 0.10, 0.12), mix(CRUST, (0.42, 0.28, 0.24), 0.5 + noise.noise(p * 4)), 0.45 + 0.55 * n.z)
    return m.add(bm, paint)


@model
def basalt():
    m, rnd, s = Model(), random.Random(5), 0.205
    for q in range(-2, 3):
        for r in range(-2, 3):
            if abs(q + r) > 2:
                continue
            x, y = s * 1.75 * (q + r / 2), s * 1.52 * r
            h = max(0.18, 1.55 - 0.55 * math.hypot(x, y) * 2 + rnd.uniform(-0.22, 0.25))
            c = mix(CRUST, (0.40, 0.34, 0.36), rnd.random())
            m.prism((x, y, 0), s * 0.97, h, m.solid(c, 0.10), 6)
            if rnd.random() < 0.5:   # still warm at the foot
                m.prism((x, y, 0), s * 1.0, 0.10 + 0.10 * rnd.random(), lambda p, n: HOT, 6)
    return m


# ---------- 8, earth: teeth of rock that break through the floor, a broken column ----------
EARTH, EARTH2, MARBLE = (0.56, 0.42, 0.30), (0.40, 0.30, 0.23), (0.80, 0.78, 0.74)


def tooth(seed, height, n):
    m, rnd = Model(), random.Random(seed)
    for i in range(n):
        h = height * (1 if i == 0 else rnd.uniform(0.35, 0.65))
        r = 0.17 * h + 0.09
        x = 0 if i == 0 else rnd.uniform(-0.55, 0.55)
        bend = Matrix.Identity(4)
        bend[0][2], bend[1][2] = rnd.uniform(-0.25, 0.25) + x * 0.5, -0.12
        rows = [(r * 1.15, -0.05), (r, h * 0.22), (r * 0.74, h * 0.50), (r * 0.42, h * 0.78), (0.0, h)]
        c1 = mix(EARTH, (0.70, 0.55, 0.38), rnd.random() * 0.6)
        side = lambda p, nn, a=c1: mix(EARTH2, a, 0.45 + 0.55 * nn.x + 0.25 * (math.sin(p.z * 11 + p.x * 3) > 0.35))
        turned = rnd.uniform(0, 6)
        m.lathe(rows, side, 5, (x, 0 if i == 0 else rnd.uniform(-0.25, 0.25), 0), bend @ turn(z=turned), lambda a, z, s=seed + i: 1 + 0.16 * math.sin(a * 2 + s + z * 3))
    for i in range(9):   # the floor it came through
        a = i * TAU / 9 + rnd.random() * 0.4
        m.box((math.cos(a) * 0.50, math.sin(a) * 0.42, 0.07), (0.34, 0.26, 0.09), (0.70, 0.78, 0.72), 0.015, turn(rnd.uniform(-0.3, 0.3), -0.55, a))
    return m


@model
def tooth_0(): return tooth(2, 2.5, 4)


@model
def tooth_1(): return tooth(9, 1.7, 5)


@model
def tooth_2(): return tooth(14, 1.1, 4)


@model
def column():
    m, rnd = Model().box((0, 0, 0.12), (1.0, 1.0, 0.24), MARBLE, 0.04), random.Random(3)
    m.lathe([(0.42, 0.24), (0.42, 0.34), (0.35, 0.40)], MARBLE, 16)
    flute = lambda a, z: 1 - 0.07 * abs(math.sin(a * 8))
    top = lambda a: 1.85 + 0.30 * math.sin(a * 1.0 + 0.6) + 0.10 * math.sin(a * 3)
    bm, seg = bmesh.new(), 48
    low = [bm.verts.new((math.cos(TAU * i / seg) * 0.34 * flute(TAU * i / seg, 0), math.sin(TAU * i / seg) * 0.34 * flute(TAU * i / seg, 0), 0.38)) for i in range(seg)]
    high = [bm.verts.new((v.co.x * 0.92, v.co.y * 0.92, top(TAU * i / seg) + 0.03 * rnd.random())) for i, v in enumerate(low)]
    mid = bm.verts.new((0, 0, 1.80))
    for i in range(seg):
        j = (i + 1) % seg
        bm.faces.new((low[i], low[j], high[j], high[i]))
        bm.faces.new((high[i], high[j], mid))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    m.add(bm, m.solid(MARBLE, 0.12))
    m.lathe([(0.32, -0.36), (0.33, 0.36)], MARBLE, 24, (0.78, -0.15, 0.30), turn(x=math.pi / 2 - 0.1, z=0.5), flute)
    for i in range(7):
        m.stone((rnd.uniform(-0.9, 1.1), rnd.uniform(-0.65, 0.5), 0.07), (rnd.uniform(0.07, 0.17),) * 2 + (0.09,), MARBLE, i, 0.3, 1)
    return m


# ---------- what closes the place behind them: pieces three squares wide, side by side ----------
@model
def wall_rock():
    m, rnd = Model(), random.Random(31)
    for row in range(5):
        x = -1.62 + rnd.uniform(-0.1, 0.1)
        while x < 1.6:
            w = rnd.uniform(0.55, 1.05)
            z = 0.34 + row * 0.62
            tint = mix((0.60, 0.56, 0.54), (0.80, 0.74, 0.68), rnd.random())
            m.stone((x + w / 2, 0.10 * row + rnd.uniform(-0.08, 0.12), z), (w * 0.66, 0.42, 0.46), tint, int(x * 90) + row * 31, 0.26, 2, turn(z=rnd.uniform(-0.3, 0.3)))
            x += w * 0.92
    return m


@model
def wall_water():
    """tiles, a shelf, and sheets of water that fall from it"""
    m = Model()
    for i in range(6):
        for j in range(6):
            v = 0.93 + 0.07 * ((i * 7 + j * 3) % 5) / 4
            c = (0.52 * v, 0.80 * v, 0.90 * v) if (i + j) % 2 else (0.70 * v, 0.90 * v, 0.96 * v)
            m.box((-1.25 + i * 0.5, 0.1, 0.25 + j * 0.5), (0.47, 0.16, 0.47), c, 0.02)
    m.box((0, -0.10, 3.10), (3.0, 0.62, 0.22), (0.93, 0.95, 0.98), 0.04)
    for x, w in ((-0.95, 0.62), (0.75, 0.9)):
        bm, seg = bmesh.new(), 14
        rows = [[bm.verts.new((x + (i / seg - 0.5) * w * (1 + 0.12 * (1 - z / 3.1)), y - 0.035 * math.sin(i * 1.9 + z * 2), z)) for i in range(seg + 1)] for z, y in ((3.23, -0.12), (3.20, -0.40), (2.9, -0.50), (2.0, -0.54), (1.0, -0.56), (0.0, -0.62))]
        for a, b in zip(rows, rows[1:]):
            for i in range(seg):
                bm.faces.new((b[i], b[i + 1], a[i + 1], a[i]))
        m.add(bm, lambda p, n: mix((0.42, 0.76, 0.98), (1.12, 1.14, 1.15), 0.5 + 0.5 * math.sin(p.x * 21 + math.sin(p.z * 2)) - 0.1 + max(0, 0.6 - p.z)))
        for i in range(9):
            m.stone((x + (i / 8 - 0.5) * w * 1.3, -0.68, 0.05), (0.14, 0.14, 0.10), FOAM, i, 0.2, 1)
    return m


@model
def wall_bolt():
    m = Model().box((0, 0.15, 1.6), (3.0, 0.25, 3.2), (0.25, 0.27, 0.34), 0.0)
    for i in range(2):
        m.box((-0.75 + i * 1.5, -0.02, 1.75), (1.36, 0.14, 2.5), (0.42, 0.45, 0.54), 0.05)
        for k in range(5):   # slits for the air
            m.box((-0.75 + i * 1.5, -0.11, 1.05 + k * 0.15), (0.9, 0.05, 0.06), (0.16, 0.17, 0.22), 0.01)
        m.box((-0.75 + i * 1.5, -0.11, 2.35), (0.95, 0.05, 0.42), (0.10, 0.20, 0.22), 0.01)
        line = []
        for k in range(20):
            line.append((-1.15 + i * 1.5 + k * 0.042, -0.15, 2.35 + (0.13 if k % 7 == 3 else -0.10 if k % 7 == 4 else 0.0)))
        m.tube(line, 0.013, lambda p, n: (0.45, 1.75, 1.45), 4)
    for z in (0.18, 0.34):
        m.tube([(-1.5, -0.14, z), (1.5, -0.14, z)], 0.065, COPPER if z < 0.3 else STEEL, 8)
    for i in range(12):   # a belt of stripes
        m.box((-1.375 + i * 0.25, -0.12, 0.62), (0.25, 0.06, 0.16), BELT if i % 2 else (0.14, 0.14, 0.17), 0.0)
    m.box((0, -0.02, 3.16), (3.0, 0.42, 0.14), STEEL, 0.03)
    return m


@model
def wall_grass():
    """a glass house: white ribs, and green that climbs on them"""
    m, rnd = Model(), random.Random(8)
    white = (0.95, 0.97, 0.94)
    for i in range(4):
        m.box((-1.5 + i, 0.05, 1.65), (0.09, 0.12, 3.3), white, 0.015)
    for z in (0.95, 2.05, 3.2):
        m.box((0, 0.05, z), (3.0, 0.10, 0.08), white, 0.015)
    m.box((0, 0.14, 1.65), (3.0, 0.02, 3.3), lambda p, n: mix((0.55, 0.80, 0.70), (0.76, 0.93, 0.95), p.z / 3.3 + 0.10 * math.sin(p.x * 3 + p.z * 4)), 0.0)
    for i in range(26):   # leaves far behind the glass
        m.stone((rnd.uniform(-1.4, 1.4), 0.11, rnd.uniform(0.1, 1.9)), (rnd.uniform(0.18, 0.4), 0.04, rnd.uniform(0.18, 0.4)), mix((0.30, 0.60, 0.38), (0.52, 0.78, 0.46), rnd.random()), i, 0.2, 1)
    for i in range(44):
        u = rnd.random()
        rib = -1.5 + rnd.randrange(4)
        p = Vector((rib + rnd.uniform(-0.16, 0.16), -0.06, 3.1 * u * u ** 0.2))
        m.join(blade(rnd.uniform(0.18, 0.30), 0.085, -0.03, LEAF, LEAF2, 0.3, 1), Matrix.Translation(p) @ turn(rnd.uniform(-1.6, -0.9), 0, 0) @ turn(z=rnd.uniform(0, TAU)))
    for i in range(6):
        m.join(roses(Vector((-1.5 + rnd.randrange(4) + rnd.uniform(-0.12, 0.12), -0.16, rnd.uniform(0.5, 2.9))), 0.13, [ROSE, PINK, (0.99, 0.95, 0.90)][i % 3], i + 40))
    return m


@model
def shard():
    """a piece of floor thrown up on its edge"""
    m = Model()
    m.box((0, 0, 0.42), (1.05, 0.95, 0.18), (0.72, 0.80, 0.75), 0.03, turn(0.75, 0.25, 0.2))
    m.box((0.62, -0.25, 0.20), (0.55, 0.60, 0.16), (0.66, 0.74, 0.70), 0.03, turn(0.4, -0.6, 0.9))
    for i in range(5):
        m.stone((-0.5 + i * 0.27, 0.30 - 0.12 * (i % 2), 0.12), (0.22, 0.18, 0.17), EARTH2, i, 0.3, 1)
    return m


# ---------- the four of the league and the champion ----------
ICE, ICE2, SNOW = (0.62, 0.86, 0.98), (0.24, 0.52, 0.86), (0.94, 0.97, 1.0)


def crystals(seed, height, n, spread):
    """ice that shot up out of the floor: clear edges, a white tip, deep blue at the foot"""
    m, rnd = Model(), random.Random(seed)
    for i in range(n):
        h = height if i == 0 else height * rnd.uniform(0.30, 0.72)
        a = i * 2.4 + rnd.random()
        d = 0 if i == 0 else spread * rnd.uniform(0.45, 1.0)
        lean = turn(y=0.05 if i == 0 else rnd.uniform(0.18, 0.50), z=a)
        r = 0.11 * h + 0.09
        c = lambda p, nn, h=h: mix(mix(ICE2, ICE, 0.35 + 0.45 * nn.x + 0.35 * nn.z), SNOW, max(0.0, p.z / h - 0.45) + (0.35 if nn.z > 0.45 else 0))
        m.prism((math.cos(a) * d, math.sin(a) * d * 0.7, -0.08), r, h, c, 6, h * 0.30, lean, 0.80)
    for i in range(6):
        a = rnd.uniform(0, TAU)
        m.stone((math.cos(a) * spread * 1.1, math.sin(a) * spread * 0.8, 0.03), (rnd.uniform(0.12, 0.26),) * 2 + (0.11,), SNOW, seed + i, 0.2, 1)
    return m


@model
def ice_0(): return crystals(4, 3.0, 7, 0.55)


@model
def ice_1(): return crystals(11, 2.0, 6, 0.50)


@model
def ice_2(): return crystals(19, 1.05, 6, 0.42)


@model
def wall_ice():
    """a frozen waterfall: columns of ice side by side, with icicles from the edge"""
    m, rnd = Model(), random.Random(12)
    x = -1.5
    while x < 1.45:
        r = rnd.uniform(0.17, 0.30)
        h = rnd.uniform(2.6, 3.3)
        c = lambda p, n, k=rnd.random() * 0.25: mix(mix(ICE2, ICE, 0.25 + k + 0.4 * n.x - 0.25 * n.y), SNOW, max(0.0, p.z / 3.2 - 0.62) * 1.6 + max(0.0, 0.25 - p.z))
        m.lathe([(r * 1.35, 0), (r * 1.05, 0.35), (r * 0.80, h * 0.45), (r * 0.95, h * 0.8), (r * 1.2, h)], c, 7, (x + r, rnd.uniform(-0.06, 0.14), 0))
        x += r * 1.55
    m.stone((0, 0.02, 3.18), (1.72, 0.44, 0.26), SNOW, 3, 0.2, 3)
    for i in range(12):
        h = rnd.uniform(0.25, 0.8)
        m.lathe([(0.0, -h), (0.07, 0)], lambda p, n: mix(ICE, SNOW, 0.4 + 0.4 * n.x), 5, (-1.35 + i * 0.245, -0.33, 3.12))
    for i in range(7):
        m.stone((-1.4 + i * 0.46, -0.30, 0.05), (0.34, 0.26, 0.16), SNOW, i + 20, 0.2, 1)
    return m


@model
def flake():
    """a crystal of snow, lying flat"""
    m = Model()
    c = lambda p, n: mix((0.55, 0.90, 1.30), (1.25, 1.45, 1.60), p.length)
    for i in range(6):
        a = i * TAU / 6
        d = Vector((math.cos(a), math.sin(a), 0))
        s = Vector((-d.y, d.x, 0))
        m.tube([d * 0.08, d], lambda u: 0.045 * (1 - 0.5 * u), c, 4)
        for r, l in ((0.38, 0.22), (0.60, 0.26), (0.80, 0.15)):
            for q in (-1, 1):
                m.tube([d * r, d * (r + l * 0.62) + s * q * l], lambda u: 0.030 * (1 - 0.5 * u), c, 4)
        b = (i + 0.5) * TAU / 6
        m.tube([d * 0.27, Vector((math.cos(b), math.sin(b), 0)) * 0.20], 0.028, c, 4)
    m.lathe([(0.10, -0.05), (0.13, 0), (0.10, 0.05)], c, 6)
    return m


# fists and stone
WOOD, WOOD2, BRONZE, RED = (0.46, 0.27, 0.17), (0.30, 0.17, 0.12), (0.88, 0.64, 0.30), (0.80, 0.20, 0.16)


@model
def post():
    """the corner of a ring: a trunk wound with rope on a stone foot"""
    m = Model().box((0, 0, 0.14), (0.72, 0.72, 0.28), (0.56, 0.54, 0.52), 0.05)
    m.lathe([(0.20, 0.2), (0.19, 1.55), (0.23, 1.60), (0.23, 1.72), (0.10, 1.86)], WOOD, 12)
    for z in (0.62, 1.12):
        for k in range(4):
            m.tube([(math.cos(TAU * i / 14) * 0.225, math.sin(TAU * i / 14) * 0.225, z + (k - 1.5) * 0.075) for i in range(14)], 0.042, (0.90, 0.82, 0.62), 5, True)
    m.box((0, -0.215, 1.38), (0.24, 0.05, 0.24), RED, 0.02)
    return m


@model
def rope():
    """four squares of thick rope"""
    m = Model()
    for q in range(3):
        m.tube([(-2 + 4 * i / 64, 0.034 * math.cos(i * 1.05 + q * TAU / 3), 0.034 * math.sin(i * 1.05 + q * TAU / 3) - 0.05 * math.sin(i / 64 * math.pi)) for i in range(65)], 0.042, (0.93, 0.85, 0.66) if q else (0.82, 0.70, 0.50), 5)
    return m


@model
def gongframe():
    m = Model()
    for s in (-1, 1):
        m.box((s * 1.32, 0, 1.45), (0.24, 0.26, 2.9), WOOD, 0.04)
        m.box((s * 1.32, 0, 0.10), (0.42, 0.95, 0.20), WOOD2, 0.04)
        m.box((s * 1.32, 0, 3.0), (0.32, 0.34, 0.10), BRONZE, 0.02)
        for y in (-0.03, 0.03):
            m.tube([(s * 0.55, y, 2.72), (s * 0.42, y, 2.35)], 0.022, (0.9, 0.8, 0.6), 4)
    m.box((0, 0, 2.78), (3.4, 0.26, 0.22), RED, 0.04)
    m.box((0, 0, 2.96), (3.8, 0.34, 0.12), WOOD2, 0.03, None)
    for s in (-1, 1):
        m.box((s * 1.95, 0, 3.05), (0.42, 0.32, 0.12), WOOD2, 0.03, turn(y=-s * 0.45))
    return m


@model
def gong():
    """hangs from its middle, looks at us"""
    m = Model()
    rows = [(0, 0.10), (0.20, 0.09), (0.26, 0.02), (0.70, 0.02), (0.76, 0.05), (0.84, 0.03), (0.90, -0.06), (0.86, -0.12), (0, -0.10)]
    m.lathe(rows, lambda p, n: mix((0.52, 0.31, 0.12), (1.04, 0.80, 0.38), 0.35 + 0.35 * n.z - 0.45 * n.y + 0.30 * math.cos(p.length * 34)), 40, (0, 0, 0), turn(x=math.pi / 2))
    return m


@model
def drum():
    m = Model()
    m.lathe([(0.62, -0.62), (0.80, -0.25), (0.84, 0), (0.80, 0.25), (0.62, 0.62)], lambda p, n: mix((0.42, 0.10, 0.08), (0.86, 0.24, 0.17), 0.5 + 0.4 * n.x + 0.3 * n.z), 24, (0, 0, 1.02), turn(x=math.pi / 2))
    m.lathe([(0, -0.02), (0.60, 0), (0.60, 0.05), (0, 0.05)], (0.96, 0.90, 0.76), 24, (0, -0.60, 1.02), turn(x=math.pi / 2))
    for i in range(16):
        a = TAU * i / 16
        m.stone((math.cos(a) * 0.63, -0.56, 1.02 + math.sin(a) * 0.63), (0.05, 0.05, 0.05), BRONZE, i, 0, 1)
    for s in (-1, 1):
        m.box((s * 0.62, 0, 0.30), (0.16, 1.0, 0.62), WOOD2, 0.03, turn(y=-s * 0.35))
    return m


@model
def brazier():
    m = Model()
    for i in range(3):
        a = TAU * i / 3 + 0.5
        m.tube([(math.cos(a) * 0.42, math.sin(a) * 0.42, 0), (math.cos(a) * 0.14, math.sin(a) * 0.14, 0.62), (math.cos(a) * 0.36, math.sin(a) * 0.36, 0.98)], 0.045, (0.28, 0.26, 0.30), 6)
    m.lathe([(0.10, 0.60), (0.36, 0.78), (0.46, 1.02), (0.42, 1.03), (0.30, 0.88), (0, 0.84)], (0.40, 0.36, 0.38), 14)
    for i in range(7):
        a = i * 2.4
        m.stone((math.cos(a) * 0.2, math.sin(a) * 0.2, 0.96), (0.12, 0.12, 0.09), lambda p, n: mix((0.30, 0.06, 0.03), (1.9, 0.75, 0.15), n.z), i, 0.3, 1)
    return m


# ghosts
GRAVE, GRAVE2, VIOLET, DUSK = (0.50, 0.48, 0.60), (0.33, 0.30, 0.44), (0.50, 0.20, 0.62), (0.24, 0.13, 0.34)


def arched(m, w, h, y, depth, colour, bevel=0.0):
    """an upright slab with a round top"""
    bm = bmesh.new()
    line = [(-w / 2, 0), (w / 2, 0)] + [(math.cos(TAU / 2 * i / 12) * w / 2, h - w / 2 + math.sin(TAU / 2 * i / 12) * w / 2) for i in range(13)]
    front, back = [bm.verts.new((x, y - depth / 2, z)) for x, z in line], [bm.verts.new((x, y + depth / 2, z)) for x, z in line]
    bm.faces.new(front)
    bm.faces.new(back[::-1])
    for i in range(len(line)):
        j = (i + 1) % len(line)
        bm.faces.new((front[j], front[i], back[i], back[j]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    if bevel:
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bevel, segments=1, affect='EDGES', profile=0.5)
    return m.add(bm, colour if callable(colour) else m.solid(colour, 0.2))


def grave(seed, h, cross):
    m, rnd = Model(), random.Random(seed)
    tilt = turn(y=rnd.uniform(-0.16, 0.16), x=rnd.uniform(-0.10, 0.04))
    s = Model()
    if cross:
        s.box((0, 0, h * 0.5), (0.22, 0.17, h), GRAVE, 0.04)
        s.box((0, 0, h * 0.70), (0.72, 0.17, 0.20), GRAVE, 0.04)
        s.tube([(math.cos(TAU * i / 16) * 0.27, 0, h * 0.70 + math.sin(TAU * i / 16) * 0.27) for i in range(16)], 0.045, GRAVE, 5, True)
    else:
        arched(s, 0.86, h, 0, 0.24, GRAVE, 0.03)
        for k in range(3):
            s.box((0, -0.125, h * 0.62 - k * 0.13), (0.46 - 0.10 * (k == 2), 0.03, 0.045), GRAVE2, 0.0)
    m.join(s, tilt)
    m.box((0, 0, 0.06), (1.1, 0.5, 0.14), GRAVE2, 0.03)
    for i in range(6):
        m.stone((rnd.uniform(-0.6, 0.6), rnd.uniform(-0.35, -0.1), 0.04), (rnd.uniform(0.08, 0.2),) * 2 + (0.09,), (0.32, 0.30, 0.40) if i % 2 else (0.30, 0.42, 0.34), seed + i, 0.3, 1)
    return m


@model
def grave_0(): return grave(3, 1.35, False)


@model
def grave_1(): return grave(8, 1.60, True)


@model
def grave_2(): return grave(15, 0.95, False)


@model
def deadtree():
    m, rnd = Model(), random.Random(5)
    c = lambda p, n: mix((0.13, 0.10, 0.17), (0.38, 0.32, 0.42), 0.45 + 0.4 * n.x + 0.3 * n.z)

    def limb(p, d, length, r, deep):
        path = [p]
        for i in range(5):
            d = (d + Vector((rnd.uniform(-0.35, 0.35), rnd.uniform(-0.2, 0.2), rnd.uniform(-0.12, 0.25)))).normalized()
            path.append(path[-1] + d * length / 5)
        m.tube(path, lambda u: r * (1 - 0.6 * u), c, 6)
        if deep:
            for k in range(3):
                q = path[2 + k]
                limb(q, (d + Vector((rnd.choice((-1, 1)) * rnd.uniform(0.7, 1.2), rnd.uniform(-0.4, 0.4), rnd.uniform(0, 0.5)))).normalized(), length * 0.55, r * 0.5, deep - 1)
    limb(Vector((0, 0, -0.1)), Vector((0.1, 0, 1)), 2.2, 0.24, 2)
    for i in range(5):
        a = i * TAU / 5
        m.tube([(0, 0, 0.25), (math.cos(a) * 0.35, math.sin(a) * 0.3, 0.08), (math.cos(a) * 0.65, math.sin(a) * 0.5, -0.05)], lambda u: 0.13 * (1 - 0.7 * u), c, 5)
    return m


@model
def ironfence():
    m = Model()
    iron = (0.22, 0.19, 0.30)
    for i in range(12):
        x = -1.4 + i * 0.254
        h = 1.15 + 0.14 * (i % 2)
        m.tube([(x, 0, 0), (x, 0, h)], 0.028, iron, 5)
        m.lathe([(0.0, 0), (0.06, 0.07), (0, 0.20)], (0.55, 0.46, 0.66), 5, (x, 0, h - 0.03))
    for z in (0.22, 0.92):
        m.box((0, 0, z), (3.0, 0.05, 0.06), iron, 0.0)
    m.box((-1.5, 0, 0.72), (0.26, 0.28, 1.44), GRAVE2, 0.04)
    m.stone((-1.5, 0, 1.54), (0.17, 0.17, 0.17), GRAVE, 3, 0, 2)
    return m


@model
def moon():
    m = Model()
    rnd = random.Random(4)
    pits = [(Vector((rnd.uniform(-0.7, 0.7), -0.8, rnd.uniform(-0.7, 0.7))).normalized(), rnd.uniform(0.10, 0.26)) for _ in range(9)]
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=32, v_segments=20, radius=1)
    return m.add(bm, lambda p, n: mix((1.45, 1.38, 1.22), (1.22, 1.10, 1.24), 1.0 if any((n - c).length < r for c, r in pits) else 0.25 * (1 + n.x)))


@model
def bat():
    """one wing, from the body outwards"""
    m, bm = Model(), bmesh.new()
    top = [(0, 0.10), (0.35, 0.30), (0.75, 0.22), (1.0, -0.05)]
    low = [(0, -0.16), (0.32, -0.02), (0.58, -0.10), (1.0, -0.05)]
    a, b = [bm.verts.new((x, y, 0)) for x, y in top], [bm.verts.new((x, y, 0.001)) for x, y in low[:-1]]
    bm.faces.new((a[0], a[1], b[1], b[0]))
    bm.faces.new((a[1], a[2], b[2], b[1]))
    bm.faces.new((a[2], a[3], b[2]))
    m.add(bm, lambda p, n: mix((0.13, 0.08, 0.20), (0.34, 0.20, 0.46), p.length))
    return m.stone((0, 0, 0), (0.09, 0.16, 0.08), (0.20, 0.13, 0.28), 1, 0.1, 1)


# dragons
HORN, HORN2, SCALE, SCALE2 = (0.72, 0.68, 0.64), (0.36, 0.33, 0.38), (0.30, 0.56, 0.60), (0.12, 0.26, 0.38)


def fang(height, lean, seed):
    """the great tooth of the room: rings of growth, a cuff of bronze"""
    m = Model()
    path = [(lean * (i / 14) ** 2, 0, 0.25 + height * i / 14) for i in range(15)]
    m.tube(path, lambda u: 0.44 * (height / 3) ** 0.6 * (1 - u) ** 0.72 * (1 + 0.035 * math.sin(u * 60)) + 0.004, lambda p, n: mix(HORN2, HORN, 0.35 + 0.35 * n.x + 0.45 * n.z + 0.30 * p.z / height), 12)
    k = (height / 3) ** 0.6
    m.lathe([(0.52 * k, 0.02), (0.56 * k, 0.22), (0.50 * k, 0.40), (0.42 * k, 0.42)], (0.86, 0.66, 0.26), 12)
    m.box((0, 0, 0.08), (1.35 * k, 1.2 * k, 0.18), (0.50, 0.46, 0.52), 0.04)
    for i in range(6):
        a = TAU * i / 6
        m.stone((math.cos(a) * 0.55 * k, math.sin(a) * 0.55 * k, 0.26), (0.07, 0.07, 0.07), (0.95, 0.35, 0.22), i, 0, 1)
    return m


@model
def fang_1(): return fang(2.3, -0.65, 2)


@model
def fang_2(): return fang(1.3, -0.35, 3)


@model
def dragon():
    """a stone dragon wound round its pillar; it looks to the right, towards the ground (mirrored for the other side)"""
    m = Model()
    m.box((0, 0, 0.16), (1.7, 1.5, 0.32), (0.46, 0.44, 0.52), 0.06)
    m.lathe([(0.40, 0.3), (0.34, 0.5), (0.32, 2.5), (0.44, 2.7), (0.44, 2.85)], (0.58, 0.55, 0.62), 14)
    c = lambda p, n: mix(SCALE2, SCALE, 0.35 + 0.4 * n.z + 0.3 * n.x - 0.25 * n.y + 0.25 * math.sin(p.z * 26 + p.x * 9))
    path = []
    for i in range(70):   # the body goes up round the pillar and leans out over the ground
        u = i / 69
        if u < 0.74:
            a = 2.6 + u / 0.74 * TAU * 2.1
            r = 0.62 - 0.10 * u
            path.append(Vector((math.cos(a) * r, math.sin(a) * r, 0.35 + 2.5 * u / 0.74)))
        else:
            q = (u - 0.74) / 0.26
            s = path[51]
            path.append(Vector((s.x + (1.02 - s.x) * q, s.y + (-0.42 - s.y) * q, s.z + 0.85 * math.sin(q * 2.5))))
    m.tube(path, lambda u: 0.06 + 0.20 * min(1, u * 4) - 0.05 * max(0, u - 0.7), c, 10)
    for i in range(6, 68, 3):   # a comb along the back
        p, d = path[i], (path[min(69, i + 1)] - path[i - 1]).normalized()
        out = Vector((p.x, p.y, 0.12)).normalized() if i < 52 else Vector((0, 0, 1))
        m.lathe([(0.075, 0), (0, 0.26)], (0.90, 0.70, 0.30), 4, p + out * 0.17, out.to_track_quat('Z', 'Y').to_matrix().to_4x4())
    h = path[-1]
    head = Model()
    head.stone((0, 0, 0.05), (0.36, 0.27, 0.25), c, 2, 0.10, 3)
    head.stone((0.36, 0, 0.02), (0.36, 0.19, 0.13), c, 3, 0.08, 2)
    head.stone((0.30, 0, -0.17), (0.34, 0.16, 0.07), c, 4, 0.08, 2, turn(y=0.28))
    for s in (-1, 1):
        head.tube([(-0.12, s * 0.15, 0.22), (-0.42, s * 0.24, 0.42), (-0.78, s * 0.26, 0.46)], lambda u: 0.08 * (1 - u) + 0.008, HORN, 6)
        head.tube([(-0.05, s * 0.24, 0.02), (-0.34, s * 0.42, 0.0), (-0.58, s * 0.46, 0.10)], lambda u: 0.055 * (1 - u) + 0.006, (0.90, 0.70, 0.30), 5)
        head.stone((0.17, s * 0.205, 0.13), (0.085, 0.05, 0.05), lambda p, n: (2.0, 0.85, 0.20), 5, 0, 2)
        head.box((0.10, s * 0.21, 0.205), (0.28, 0.07, 0.06), SCALE2, 0.01, turn(y=0.35))
        for k in range(3):
            head.lathe([(0.03, 0), (0, -0.11)], (0.97, 0.95, 0.88), 4, (0.36 + k * 0.12, s * (0.13 - 0.02 * k), -0.04))
        head.stone((0.66, s * 0.07, 0.10), (0.05, 0.04, 0.04), SCALE2, 1, 0, 1)
    m.join(head, Matrix.Translation(h + Vector((0.12, 0, 0.0))) @ turn(y=0.32, z=-0.45))
    return m


# the champion
IVORY, GILT = (0.90, 0.87, 0.80), (0.98, 0.78, 0.32)


@model
def pedestal():
    m = Model().box((0, 0, 0.10), (1.15, 1.0, 0.20), IVORY, 0.03)
    m.box((0, 0, 0.25), (0.95, 0.82, 0.12), GILT, 0.02)
    m.lathe([(0.40, 0.3), (0.33, 0.42), (0.31, 1.0), (0.40, 1.14), (0.46, 1.16), (0.46, 1.26)], IVORY, 20, (0, 0, 0), None, lambda a, z: 1 - 0.06 * abs(math.sin(a * 6)) * (0.42 <= z <= 1.0))
    m.lathe([(0.47, 1.15), (0.50, 1.19), (0.47, 1.23)], GILT, 20)
    return m


@model
def lighttower():
    m = Model()
    steel = (0.44, 0.44, 0.54)
    for x, y in ((-0.3, -0.3), (0.3, -0.3), (0.3, 0.3), (-0.3, 0.3)):
        m.tube([(x, y, 0), (x * 0.55, y * 0.55, 3.2)], 0.045, steel, 5)
    for k in range(5):
        z, r = k * 0.64, 0.3 * (1 - 0.45 * k / 5)
        q = 0.3 * (1 - 0.45 * (k + 1) / 5)
        for a, b in (((-1, -1), (1, -1)), ((1, -1), (1, 1)), ((-1, -1), (-1, 1))):
            m.tube([(a[0] * r, a[1] * r, z), (b[0] * q, b[1] * q, z + 0.64)], 0.022, steel, 4)
    m.box((0, 0, 0.09), (0.95, 0.95, 0.18), IVORY, 0.03)
    m.box((0, -0.05, 3.42), (1.35, 0.22, 0.62), (0.26, 0.26, 0.34), 0.03, turn(x=-0.30))
    for i in range(3):
        for j in range(2):
            m.stone((-0.42 + i * 0.42, -0.19 - 0.05 * (1 - j), 3.29 + j * 0.27), (0.15, 0.05, 0.11), lambda p, n: (2.1, 1.95, 1.6), i, 0, 2)
    return m


@model
def pennant():
    """a long cloth with a gilded diamond"""
    m = Model().tube([(-0.62, 0, 3.0), (0.62, 0, 3.0)], 0.05, GILT, 8)
    bm, cols, rows = bmesh.new(), 8, 14
    grid = [[bm.verts.new((-0.5 + i / cols, 0.05 * math.sin(i * 1.1 + j * 0.5), 2.97 - j / rows * (2.35 + (0.35 * (1 - abs(i / cols - 0.5) * 2)) * (j == rows)))) for i in range(cols + 1)] for j in range(rows + 1)]
    for j in range(rows):
        for i in range(cols):
            bm.faces.new((grid[j + 1][i], grid[j + 1][i + 1], grid[j][i + 1], grid[j][i]))

    def cloth(p, n):
        d = abs(p.x) / 0.30 + abs(p.z - 1.95) / 0.42
        if abs(p.x) > 0.42 or 0.72 < d < 1.05 or d < 0.30:
            return GILT
        return mix((0.24, 0.08, 0.34), (0.52, 0.20, 0.66), 0.5 + 6 * n.x * 0.1 + 0.4 * math.sin(p.x * 9))
    m.add(bm, cloth)
    m.tube([(0, 0.12, 0), (0, 0.12, 3.25)], 0.05, (0.42, 0.38, 0.46), 7)
    return m.box((0, 0.12, 0.08), (0.6, 0.6, 0.16), IVORY, 0.03)


@model
def wall_champ():
    m = Model().box((0, 0.15, 1.5), (3.0, 0.3, 3.0), (0.33, 0.16, 0.44), 0.0)
    for i in range(3):
        m.box((-1 + i, -0.02, 1.45), (0.80, 0.08, 2.1), lambda p, n: mix((0.28, 0.12, 0.40), (0.56, 0.26, 0.66), p.z / 2.6), 0.03)
        m.box((-1.5 + i, -0.08, 1.5), (0.16, 0.20, 3.0), IVORY, 0.03)
    for z, h in ((0.16, 0.32), (2.86, 0.28)):
        m.box((0, -0.08, z), (3.0, 0.34, h), IVORY, 0.03)
    m.box((0, -0.26, 2.70), (3.0, 0.05, 0.06), lambda p, n: (1.8, 1.35, 0.55), 0.0)
    return m


# ---------- the great moment of each of the five ----------
@model
def icefan():
    """blades of ice that open behind her like a fan, the longest in the middle"""
    m = Model()
    for i in range(11):
        a = (i - 5) / 5
        h = 4.5 - 1.7 * a * a - 0.35 * (i % 2)
        c = lambda p, n, h=h: mix(mix(ICE2, ICE, 0.30 + 0.5 * n.x + 0.35 * n.z + 0.35 * p.length / h), (1.02, 1.08, 1.12), max(0.0, p.length / h - 0.45) * 1.5)
        s = Model().prism((0, 0, 0), 0.30 - 0.04 * (i % 2), h, c, 6, h * 0.42, None, 1.25)
        m.join(s, Matrix.Translation((a * 0.75, 0.05 * abs(i - 5), -0.1)) @ turn(y=a * 1.22) @ Matrix.Diagonal((1, 0.42, 1, 1)))
    for i in range(9):
        a = (i - 4) / 4
        m.stone((a * 1.5, -0.22, 0.10), (0.36, 0.30, 0.24 - 0.10 * abs(a)), SNOW, i + 40, 0.2, 1)
    return m


@model
def icelamp():
    """a lantern cut from ice, with a cold light in it"""
    m = Model().box((0, 0, 0.12), (0.72, 0.72, 0.24), SNOW, 0.06)
    m.prism((0, 0, 0.2), 0.16, 0.62, lambda p, n: mix(ICE2, ICE, 0.45 + 0.4 * n.x + 0.3 * n.z), 6)
    m.box((0, 0, 0.88), (0.62, 0.62, 0.12), ICE, 0.03)
    m.stone((0, 0, 1.18), (0.17, 0.17, 0.24), lambda p, n: (1.5, 2.1, 2.6), 1, 0, 2)
    for x in (-1, 1):
        for y in (-1, 1):
            m.box((x * 0.25, y * 0.25, 1.18), (0.08, 0.08, 0.52), ICE, 0.01)
    m.lathe([(0.52, 1.42), (0.42, 1.52), (0.10, 1.86), (0.0, 2.15)], lambda p, n: mix(ICE, SNOW, 0.3 + 0.7 * n.z), 6)
    return m


@model
def fist():
    """a great fist of stone on its foot, the fingers towards us"""
    m = Model()
    c = lambda p, n: mix((0.26, 0.22, 0.22), (0.74, 0.66, 0.60), 0.42 + 0.35 * n.z + 0.22 * n.x - 0.20 * n.y + 0.05 * noise.noise(p * 1.3))
    m.box((0, 0, 0.16), (2.0, 1.7, 0.32), (0.44, 0.38, 0.36), 0.08)
    m.box((0, 0, 0.40), (1.6, 1.35, 0.18), BRONZE, 0.05)
    m.lathe([(0.50, 0.45), (0.46, 0.9), (0.60, 1.35), (0.66, 1.5)], c, 12)
    for k in range(3):
        m.lathe([(0.54 + 0.01 * k, 0.55 + 0.20 * k), (0.60, 0.62 + 0.20 * k), (0.54, 0.69 + 0.20 * k)], (0.80, 0.24, 0.17), 14)
    m.box((0, 0.14, 2.02), (1.46, 0.95, 1.20), c, 0.24)
    seam = lambda p, n: mix(c(p, n), (0.05, 0.04, 0.05), 0.55 if abs(n.x) > 0.6 or n.z < -0.5 else 0.0)   # dark between the fingers, so that one reads four of them
    for i in range(4):
        x, z = -0.57 + 0.38 * i, 2.50 - 0.07 * abs(i - 1.3)
        m.box((x, -0.36, z), (0.37, 0.80, 0.40), seam, 0.12)
        m.box((x, -0.68, z - 0.42), (0.37, 0.34, 0.92), seam, 0.12)
    m.box((0.10, -0.80, 1.80), (0.98, 0.32, 0.36), c, 0.12, turn(y=0.16))
    m.box((0.74, -0.36, 1.86), (0.40, 0.80, 0.46), c, 0.13, turn(z=0.3))
    return m


@model
def banner():
    """a long cloth from a beam: rings and a broad stroke"""
    m = Model().tube([(-0.72, 0, 3.55), (0.72, 0, 3.55)], 0.06, WOOD2, 8)
    for s in (-1, 1):
        m.stone((s * 0.76, 0, 3.55), (0.10, 0.10, 0.10), BRONZE, 1, 0, 1)
    m.tube([(0, 0.14, 0), (0, 0.14, 3.75)], 0.065, WOOD, 8)
    m.box((0, 0.14, 0.09), (0.7, 0.6, 0.18), (0.56, 0.54, 0.52), 0.04)
    bm, cols, rows = bmesh.new(), 14, 34
    grid = [[bm.verts.new((-0.6 + 1.2 * i / cols, 0.05 * math.sin(i * 0.7 + j * 0.24), 3.5 - 2.75 * j / rows)) for i in range(cols + 1)] for j in range(rows + 1)]
    for j in range(rows):
        for i in range(cols):
            bm.faces.new((grid[j + 1][i], grid[j + 1][i + 1], grid[j][i + 1], grid[j][i]))

    def cloth(p, n):
        r = math.hypot(p.x, p.z - 2.45)
        if 0.30 < r < 0.42 or r < 0.14 or abs(p.x) > 0.52 or (p.z < 1.65 and abs(math.fmod(p.z + 9 + abs(p.x) * 0.8, 0.34) - 0.17) < 0.055):
            return (0.98, 0.92, 0.78)
        return mix((0.52, 0.09, 0.08), (0.90, 0.22, 0.15), 0.5 + 0.45 * math.sin(p.x * 8 + p.z * 2))
    return m.add(bm, cloth)


@model
def gate():
    """two pillars and the arch between them, a lamp on each"""
    m = Model()
    for s in (-1, 1):
        m.box((s * 1.55, 0, 0.18), (0.95, 0.95, 0.36), GRAVE2, 0.06)
        m.box((s * 1.55, 0, 1.45), (0.66, 0.66, 2.3), GRAVE, 0.05)
        for z in (0.75, 1.45, 2.15):
            m.box((s * 1.55, 0, z), (0.72, 0.72, 0.07), GRAVE2, 0.02)
        m.box((s * 1.55, 0, 2.68), (0.92, 0.92, 0.20), GRAVE, 0.05)
        m.stone((s * 1.55, 0, 3.02), (0.22, 0.22, 0.26), lambda p, n: (1.0, 1.7, 2.6), 3, 0, 2)
        for k in range(4):
            a = TAU * (k + 0.5) / 4
            m.tube([(s * 1.55 + math.cos(a) * 0.30, math.sin(a) * 0.30, 2.76), (s * 1.55 + math.cos(a) * 0.28, math.sin(a) * 0.28, 3.12), (s * 1.55, 0, 3.52)], 0.035, (0.14, 0.12, 0.18), 5)
    iron = (0.20, 0.17, 0.26)
    for h in (0.0, 0.26):
        m.tube([(-1.22 + 2.44 * i / 20, 0, 2.62 + h + 0.95 * math.sin(math.pi * i / 20)) for i in range(21)], 0.055, iron, 6)
    for i in range(1, 12):
        x = -1.22 + 2.44 * i / 12
        z = 2.62 + 0.95 * math.sin(math.pi * i / 12)
        m.tube([(x, 0, z), (x, 0, z + 0.26)], 0.028, iron, 4)
        m.lathe([(0.055, 0), (0.07, 0.06), (0, 0.24)], iron, 5, (x, 0, z + 0.26))
    m.tube([(math.cos(TAU * i / 18) * 0.24, 0, 3.98 + math.sin(TAU * i / 18) * 0.24) for i in range(18)], 0.04, (0.80, 0.70, 0.45), 5, True)
    return m


@model
def gateleaf():
    """one wing of it, hung at its left edge"""
    m, iron = Model(), (0.20, 0.17, 0.26)
    top = lambda x: 2.55 + 0.80 * math.sin(math.pi * 0.5 * x / 1.2)
    for i in range(8):
        x = 0.04 + i * 0.163
        m.tube([(x, 0, 0.08), (x, 0, top(x))], 0.034 if i % 7 else 0.05, iron, 5)
    for z in (0.22, 1.25):
        m.tube([(0.02, 0, z), (1.19, 0, z)], 0.045, iron, 5)
    m.tube([(0.04 + 1.15 * i / 10, 0, top(0.04 + 1.15 * i / 10)) for i in range(11)], 0.045, iron, 5)
    for k in range(3):
        m.tube([(0.22 + 0.38 * k + math.cos(a) * r, -0.03, 0.72 + math.sin(a) * r) for a, r in ((q * 0.5, 0.18 * (1 - q / 16)) for q in range(15))], 0.026, (0.62, 0.52, 0.34), 4)
    return m


@model
def spirit():
    """a small ghost of our own: a drop of light with a tail, two dark eyes and a round mouth"""
    m = Model()
    c = lambda p, n: mix((0.22, 0.48, 1.25), (1.10, 1.35, 1.60), 0.45 + 0.35 * n.z - 0.30 * n.y + 0.5 * p.z)
    m.tube([(0.30, 0.42, -0.72), (0.12, 0.38, -0.58), (-0.05, 0.22, -0.38), (0, 0.06, -0.14), (0, 0, 0.08), (0, 0, 0.26), (0, 0, 0.36)], lambda u: 0.33 * math.sin(math.pi * min(1.0, 0.03 + 0.72 * u ** 1.1)) if u < 0.8 else 0.33 * math.sqrt(max(0.0, 1 - ((u - 0.66) / 0.345) ** 2)), c, 14)
    for s in (-1, 1):
        m.stone((s * 0.115, -0.285, 0.13), (0.055, 0.05, 0.085), lambda p, n: (0.10, 0.06, 0.22), 1, 0, 2)
        m.stone((s * 0.34, -0.05, -0.02), (0.12, 0.09, 0.07), c, 1, 0, 1, turn(y=s * 0.5))
    return m.stone((0, -0.30, -0.03), (0.05, 0.04, 0.06), lambda p, n: (0.16, 0.08, 0.30), 1, 0, 2)


@model
def bonehand():
    """it reaches up out of the earth"""
    m, bone = Model(), (0.86, 0.84, 0.76)
    for i in range(9):
        a = TAU * i / 9
        m.stone((math.cos(a) * 0.36, math.sin(a) * 0.28, 0.03), (0.17, 0.14, 0.12), (0.30, 0.25, 0.30), i, 0.3, 1)
    for s in (-1, 1):
        m.tube([(s * 0.07, 0, -0.1), (s * 0.055, 0, 0.35), (s * 0.075, 0, 0.72)], 0.045, bone, 6)
    m.stone((0, 0, 0.82), (0.20, 0.09, 0.13), bone, 4, 0.15, 2)
    for i in range(5):
        a = (-1.15, -0.42, -0.10, 0.22, 0.55)[i]
        n = (0.30, 0.46, 0.52, 0.47, 0.36)[i]
        p = Vector((math.sin(a) * 0.17, 0, 0.86 + math.cos(a) * 0.06))
        d = Vector((math.sin(a), -0.05, math.cos(a)))
        for k in range(3):
            q = p + d * n / 3
            m.tube([p, q], 0.034 - 0.005 * k, bone, 5)
            m.stone(q, (0.042, 0.042, 0.042), bone, k, 0, 1)
            d = (d + Vector((0, -0.55, -0.12))).normalized()
            p = q
    return m


@model
def chapel():
    """a ruined chapel on its hill, far behind; there is light in it"""
    m = Model()
    dark = (0.27, 0.24, 0.40)
    m.stone((0, 0.4, -0.5), (4.6, 2.2, 0.9), (0.17, 0.24, 0.26), 3, 0.15, 3)
    m.box((0, 0, 1.5), (2.5, 1.8, 2.6), dark, 0.05)
    m.lathe([(1.95, 2.75), (0.0, 4.3)], (0.20, 0.15, 0.30), 4, (0, 0, 0), turn(z=math.pi / 4))
    for x in (-1.45, 1.45):
        m.box((x, -0.55, 1.4 + 0.45 * (x > 0)), (0.45, 0.6, 2.6 + 0.9 * (x > 0)), dark, 0.05)
    m.box((-1.45, 0.1, 2.6), (0.95, 0.95, 4.6), dark, 0.05)
    m.lathe([(0.82, 4.85), (0.0, 7.2)], (0.20, 0.15, 0.30), 4, (-1.45, 0.1, 0), turn(z=math.pi / 4))
    m.tube([(-1.45, 0.1, 7.1), (-1.45, 0.1, 7.7)], 0.04, (0.8, 0.7, 0.45), 5)
    lit = lambda p, n: (2.2, 1.45, 0.55)
    m.lathe([(0.46, 0), (0.46, 0.06), (0, 0.06)], lit, 16, (0, -0.90, 2.35), turn(x=math.pi / 2))
    for i in range(4):
        m.box((0, -0.99, 2.35), (0.95, 0.04, 0.05), dark, 0, turn(y=math.pi * i / 4))
    for x, z in ((-0.72, 1.15), (0.72, 1.15), (-1.45, 3.9)):
        w = Model()
        arched(w, 0.34, 0.95, 0, 0.06, lit)
        m.join(w, Matrix.Translation((x, -0.92 if z < 2 else -0.40, z - 0.4)))
    d = Model()
    arched(d, 0.72, 1.35, 0, 0.06, (0.10, 0.07, 0.16))
    return m.join(d, Matrix.Translation((0, -0.93, 0.15)))


@model
def dragonhead():
    """the head of the oldest one, cut from the wall, its mouth open towards us"""
    c = lambda p, n: mix(SCALE2, SCALE, 0.38 + 0.40 * n.z - 0.25 * n.y + 0.20 * n.x + 0.25 * noise.noise(p * 7))
    m = Model()
    m.stone((0, 0.55, 2.35), (1.35, 0.9, 1.05), c, 2, 0.08, 3)
    m.stone((0, -0.45, 2.42), (0.80, 1.25, 0.48), c, 3, 0.06, 3)
    m.stone((0, -1.30, 2.58), (0.62, 0.42, 0.34), c, 6, 0.05, 2)
    m.stone((0, -0.30, 1.22), (0.70, 1.15, 0.26), c, 4, 0.06, 3, turn(x=0.22))
    m.stone((0, 0.10, 1.75), (0.62, 0.75, 0.55), lambda p, n: mix((1.25, 0.14, 0.05), (2.1, 0.80, 0.16), 0.5 - 0.6 * p.y), 5, 0.0, 2)
    for s in (-1, 1):
        for k in range(5):
            y, h = -1.42 + 0.34 * k, (0.50, 0.30, 0.34, 0.26, 0.24)[k]
            m.lathe([(0.09, 0), (0, -h)], (0.97, 0.95, 0.88), 6, (s * (0.36 + 0.07 * min(k, 3)), y, 2.24))
            m.lathe([(0.08, 0), (0, h * 0.8)], (0.97, 0.95, 0.88), 6, (s * (0.34 + 0.06 * min(k, 3)), y + 0.22, 1.36 + 0.05 * k))
        m.stone((s * 0.66, -0.36, 2.82), (0.20, 0.24, 0.14), lambda p, n: (2.4, 1.0, 0.22), 5, 0, 2)
        m.stone((s * 0.70, -0.32, 2.99), (0.34, 0.46, 0.13), SCALE2, 7, 0.1, 2, turn(y=s * 0.45, x=0.25))
        m.stone((s * 0.24, -1.62, 2.72), (0.09, 0.08, 0.07), (0.08, 0.10, 0.16), 1, 0, 1)
        m.tube([(s * 0.65, 0.35, 3.05), (s * 1.10, 0.50, 3.60), (s * 1.75, 0.35, 3.95), (s * 2.25, 0.05, 4.45)], lambda u: 0.27 * (1 - u) ** 0.8 + 0.01, lambda p, n: mix(HORN2, HORN, 0.45 + 0.4 * n.z + 0.3 * n.x), 9)
        m.tube([(s * 1.05, 0.25, 2.45), (s * 1.70, 0.20, 2.60), (s * 2.20, 0.0, 2.95)], lambda u: 0.20 * (1 - u) + 0.01, (0.92, 0.70, 0.30), 7)
        m.tube([(s * 1.00, 0.20, 1.80), (s * 1.55, 0.15, 1.70), (s * 1.95, -0.05, 1.90)], lambda u: 0.15 * (1 - u) + 0.01, (0.92, 0.70, 0.30), 7)
        m.tube([(s * 0.45, -1.45, 2.50), (s * 1.05, -1.65, 2.25), (s * 1.45, -1.55, 1.75), (s * 1.60, -1.60, 1.25)], lambda u: 0.055 * (1 - u) + 0.012, (0.92, 0.70, 0.30), 6)
    for k in range(5):
        m.lathe([(0.17 - 0.015 * k, 0), (0, 0.52 - 0.06 * k)], (0.92, 0.70, 0.30), 5, (0, 0.62 - 0.38 * k, 3.30 - 0.12 * k), turn(x=-0.35))
    m.box((0, 0.6, 0.35), (2.6, 1.5, 0.7), (0.46, 0.44, 0.52), 0.10)
    for i in range(7):
        m.stone((-1.35 + 0.45 * i, -0.15, 0.12), (0.30, 0.26, 0.22), (0.40, 0.40, 0.48), i + 9, 0.3, 1)
    return m


@model
def wyrmhead():
    """the head of a dragon of light; it looks along x"""
    m = Model()
    c = lambda p, n: mix((0.03, 0.26, 1.17), (0.16, 0.86, 1.36), 0.40 + 0.5 * n.z + 0.2 * p.x)
    m.stone((0, 0, 0.05), (0.42, 0.30, 0.28), c, 2, 0.06, 3)
    m.stone((0.44, 0, 0.04), (0.42, 0.20, 0.13), c, 3, 0.05, 2)
    m.stone((0.36, 0, -0.16), (0.36, 0.16, 0.07), c, 4, 0.05, 2, turn(y=0.30))
    for s in (-1, 1):
        m.tube([(-0.10, s * 0.16, 0.24), (-0.50, s * 0.30, 0.50), (-1.00, s * 0.32, 0.56)], lambda u: 0.09 * (1 - u) + 0.008, (1.35, 1.10, 0.55), 6)
        m.tube([(0.70, s * 0.12, 0.02), (0.62, s * 0.48, -0.10), (0.20, s * 0.74, 0.0), (-0.20, s * 0.86, 0.12)], lambda u: 0.035 * (1 - u) + 0.008, (1.35, 1.10, 0.55), 5)
        m.stone((0.20, s * 0.23, 0.15), (0.09, 0.05, 0.05), lambda p, n: (2.6, 1.2, 0.3), 5, 0, 1)
    return m


@model
def wyrmbody():
    """one ring of its body, with a fin on top; it lies along x"""
    m = Model()
    c = lambda p, n: mix((0.02, 0.22, 1.17), (0.08, 0.72, 1.32), 0.40 + 0.6 * n.z)
    m.lathe([(0.25, -0.28), (0.30, -0.05), (0.29, 0.14), (0.25, 0.24)], c, 10, (0, 0, 0), turn(y=math.pi / 2))
    return m.lathe([(0.11, 0), (0, 0.40)], (1.35, 1.10, 0.55), 4, (-0.05, 0, 0.22), turn(y=-0.55))


@model
def crown():
    """for whoever stands at the top"""
    m = Model()
    gold = lambda p, n: mix((0.62, 0.36, 0.10), (1.14, 0.90, 0.42), 0.45 + 0.35 * n.z + 0.30 * n.x - 0.25 * n.y)
    m.lathe([(0.92, 0.0), (1.02, 0.03), (1.02, 0.14), (0.96, 0.17), (0.96, 0.40), (1.02, 0.43), (1.02, 0.52), (0.90, 0.52), (0.90, 0.0)], gold, 32)
    for i in range(8):
        a = TAU * i / 8
        r = turn(z=a)
        s = Model()
        s.tube([(0.96, -0.30, 0.50), (0.99, -0.12, 0.92), (1.04, 0, 1.34 if i % 2 == 0 else 1.05)], lambda u: 0.10 * (1 - 0.55 * u), gold, 6)
        s.tube([(0.96, 0.30, 0.50), (0.99, 0.12, 0.92), (1.04, 0, 1.34 if i % 2 == 0 else 1.05)], lambda u: 0.10 * (1 - 0.55 * u), gold, 6)
        s.stone((1.04, 0, 1.44 if i % 2 == 0 else 1.13), (0.13, 0.13, 0.13), (1.10, 0.95, 0.60), 1, 0, 2)
        t = ((0.95, 0.75, 0.42), (0.35, 0.85, 1.6), (1.6, 1.35, 0.35), (0.55, 1.45, 0.50), (1.25, 0.45, 1.7), (1.8, 0.50, 1.10), (1.9, 0.55, 0.15), (1.35, 0.95, 0.55))[i]
        s.stone((1.0, 0, 0.29), (0.07, 0.15, 0.11), lambda p, n, t=t: tuple(k * (0.8 + 0.4 * n.z) for k in t), 1, 0, 2)
        m.join(s, r)
    return m


@model
def throne():
    """steps and a high back, empty, between the eight"""
    m = Model()
    for k in range(3):
        m.box((0, -0.25 + 0.22 * k, 0.11 + 0.20 * k), (3.0 - 0.5 * k, 2.0 - 0.44 * k, 0.22), IVORY, 0.03)
        m.box((0, -1.24 + 0.44 * k, 0.19 + 0.20 * k), (3.0 - 0.5 * k, 0.03, 0.05), GILT, 0)
    m.box((0, 0.35, 1.05), (1.25, 0.9, 0.35), GILT, 0.05)
    m.box((0, 0.28, 1.26), (1.02, 0.80, 0.14), (0.62, 0.16, 0.24), 0.05)
    for s in (-1, 1):
        m.box((s * 0.68, 0.30, 1.35), (0.18, 0.9, 0.60), GILT, 0.05)
        m.lathe([(0.12, 0), (0.14, 2.35), (0.20, 2.42), (0.0, 2.75)], GILT, 8, (s * 0.72, 0.72, 0.7))
    arched(m, 1.30, 2.75, 0.76, 0.16, GILT, 0.04)
    b = Model()
    arched(b, 1.0, 1.55, 0, 0.06, (0.62, 0.16, 0.24), 0.02)
    m.join(b, Matrix.Translation((0, 0.66, 1.05)))
    for i in range(12):
        a = TAU * i / 12
        m.tube([(math.cos(a) * 0.30, 0.76, 3.05 + math.sin(a) * 0.30), (math.cos(a) * (0.72 if i % 2 else 0.90), 0.76, 3.05 + math.sin(a) * (0.72 if i % 2 else 0.90))], lambda u: 0.07 * (1 - 0.8 * u), GILT, 5)
    return m.stone((0, 0.70, 3.05), (0.32, 0.12, 0.32), lambda p, n: (1.9, 1.5, 0.7), 1, 0, 2)


# the hall
@model
def dais():
    """a round stage in two steps, a line of light in its edge"""
    m = Model()
    m.lathe([(1.52, 0), (1.52, 0.13), (1.46, 0.15), (1.24, 0.15), (1.24, 0.27), (1.18, 0.29)], IVORY, 40)
    m.lathe([(1.535, 0.05), (1.55, 0.075), (1.535, 0.10)], lambda p, n: (1.9, 1.4, 0.55), 40)
    m.lathe([(1.255, 0.19), (1.27, 0.215), (1.255, 0.24)], lambda p, n: (1.9, 1.4, 0.55), 40)
    m.lathe([(0.98, 0.27), (0.98, 0.300)], GILT, 40)
    return m.lathe([(0.88, 0.28), (0.88, 0.312)], (0.62, 0.16, 0.24), 40)


@model
def laurel():
    """a wreath of gold, open at the top"""
    m = Model()
    gold = lambda p, n: mix((0.60, 0.38, 0.10), (1.12, 0.90, 0.42), 0.5 + 0.35 * n.z + 0.25 * n.x - 0.30 * n.y)
    for s in (-1, 1):
        at = lambda u: Vector((s * math.sin(0.10 + u * 2.55) * 1.5, 0, 1.6 - math.cos(0.10 + u * 2.55) * 1.5))
        m.tube([at(i / 20) for i in range(21)], lambda u: 0.05 * (1 - 0.5 * u), gold, 6)
        for i in range(15):
            u = 0.04 + i / 15.5
            p, d = at(u), (at(u + 0.02) - at(u)).normalized()
            for q in (-1, 1):
                w = (d + Vector((-d.z, 0, d.x)) * q * 0.75 + Vector((0, -0.25, 0))).normalized()
                l = 0.50 - 0.16 * u
                k = Model().stone((0, 0, l * 0.5), (0.105, 0.035, l * 0.55), gold, 1, 0, 1)
                m.join(k, Matrix.Translation(p) @ w.to_track_quat('Z', 'Y').to_matrix().to_4x4())
    m.stone((0, -0.08, 0.10), (0.20, 0.12, 0.16), (0.80, 0.20, 0.24), 1, 0, 2)
    for s in (-1, 1):
        m.box((s * 0.26, -0.06, -0.12), (0.17, 0.05, 0.52), (0.72, 0.16, 0.20), 0.02, turn(y=-s * 0.5))
    return m


@model
def trophy():
    m = Model()
    gold = lambda p, n: mix((0.60, 0.36, 0.10), (1.14, 0.92, 0.44), 0.45 + 0.30 * n.z + 0.35 * n.x - 0.25 * n.y)
    m.box((0, 0, 0.14), (0.95, 0.95, 0.28), (0.26, 0.12, 0.20), 0.04)
    m.lathe([(0.36, 0.28), (0.34, 0.36), (0.12, 0.50), (0.10, 0.72), (0.18, 0.80), (0.44, 1.05), (0.60, 1.45), (0.64, 1.85), (0.69, 1.90), (0.60, 1.90), (0.52, 1.50), (0, 1.15)], gold, 26)
    for s in (-1, 1):
        m.tube([(s * 0.60, 0, 1.70), (s * 0.92, 0, 1.72), (s * 0.98, 0, 1.40), (s * 0.70, 0, 1.12), (s * 0.46, 0, 1.08)], 0.06, gold, 8)
    pts = []
    for i in range(10):
        a = math.pi / 2 + TAU * i / 10
        r = 0.26 if i % 2 == 0 else 0.11
        pts.append((math.cos(a) * r, -0.62 - 0.02 * (i % 2), 1.45 + math.sin(a) * r))
    bm = bmesh.new()
    v = [bm.verts.new(p) for p in pts]
    c = bm.verts.new((0, -0.68, 1.45))
    for i in range(10):
        bm.faces.new((v[i], v[(i + 1) % 10], c))
    return m.add(bm, lambda p, n: (1.9, 1.7, 1.0))


@model
def drape():
    """a heavy curtain, gathered at its side (mirrored for the other one)"""
    m, bm, cols, rows = Model(), bmesh.new(), 44, 16
    g = lambda i, j: (lambda u, z: ((-0.95 + 1.9 * u) * (1 - 0.42 * math.exp(-((z - 1.25) / 0.8) ** 2)) - 0.36 * math.exp(-((z - 1.25) / 0.8) ** 2), 0.11 * math.sin(u * 34), z))(i / cols, 4.4 * j / rows)
    grid = [[bm.verts.new(g(i, j)) for i in range(cols + 1)] for j in range(rows + 1)]
    for j in range(rows):
        for i in range(cols):
            bm.faces.new((grid[j][i], grid[j][i + 1], grid[j + 1][i + 1], grid[j + 1][i]))
    m.add(bm, lambda p, n: GILT if p.z < 0.2 else mix((0.30, 0.04, 0.09), (0.86, 0.16, 0.20), 0.5 - 0.9 * n.y * abs(n.y) + 0.45 * n.x))
    return m.tube([(-0.93, -0.12, 1.30), (-0.45, -0.17, 1.18), (0.12, -0.13, 1.30)], 0.07, GILT, 7)


bpy.ops.wm.read_factory_settings(use_empty=True)
made = {}
if ONLY - set(MAKE):
    sys.exit('no such shape: ' + ' '.join(sorted(ONLY - set(MAKE))))
for name, make in MAKE.items():
    if ONLY and name not in ONLY:
        continue
    noise.seed_set(7)
    made[name] = make().done()
    made[name].save(name)

# ---------- all of them in one picture ----------
mat = bpy.data.materials.new('v')
mat.use_nodes = True
nt = mat.node_tree
bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
col = nt.nodes.new('ShaderNodeVertexColor')
col.layer_name = 'Col'
nt.links.new(col.outputs[0], bsdf.inputs['Base Color'])
WIDE = 7
for i, (name, m) in enumerate(made.items()):
    me = bpy.data.meshes.new(name)
    me.from_pydata([p for t in m.tris for p, _, _ in t], [], [(j * 3, j * 3 + 1, j * 3 + 2) for j in range(len(m.tris))])
    ca = me.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER')
    for j, c in enumerate([c for t in m.tris for _, _, c in t]):
        ca.data[j].color = (*(min(1.0, k) ** 2.2 for k in c), 1)
    me.materials.append(mat)
    ob = bpy.data.objects.new(name, me)
    ob.location = ((i % WIDE - (WIDE - 1) / 2) * 3.6, -(i // WIDE) * 4.0 + 6, 0)
    bpy.context.collection.objects.link(ob)
bpy.ops.mesh.primitive_plane_add(size=90)
ground = bpy.data.materials.new('g')
ground.use_nodes = True
next(n for n in ground.node_tree.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color'].default_value = (0.20, 0.22, 0.27, 1)
bpy.context.object.data.materials.append(ground)
bpy.ops.object.light_add(type='SUN', rotation=(0.75, 0.25, 0.6))
bpy.context.object.data.energy = 3.4
sc = bpy.context.scene
sc.world = bpy.data.worlds.new('w')
sc.world.use_nodes = True
for n in sc.world.node_tree.nodes:
    if n.type == 'BACKGROUND':
        n.inputs[0].default_value = (0.5, 0.58, 0.75, 1)
        n.inputs[1].default_value = 0.6
bpy.ops.object.camera_add(location=(0, -24, 19), rotation=(0.90, 0, 0))
sc.camera = bpy.context.object
sc.camera.data.lens = 38
for engine in ('BLENDER_EEVEE', 'BLENDER_EEVEE_NEXT', 'CYCLES'):
    try:
        sc.render.engine = engine
        break
    except TypeError:
        pass
sc.render.resolution_x, sc.render.resolution_y = 1800, 1250
sc.view_settings.view_transform = 'Standard'
sc.render.filepath = os.path.join(OUT, '..', 'shots', 'leaders.png')
bpy.ops.render.render(write_still=True)
