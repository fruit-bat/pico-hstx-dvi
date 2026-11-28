#!/usr/bin/env python3
# Generates the models in ../src/ship_model.c from their corners.
# The faces and edges of each hull are found from the convex hull of its corners,
# so each edge knows the two faces it joins, for hiding the edges at the back.
# Details such as engines are added as shapes on the faces they sit on, or as
# lines, which are shown when the faces they are fixed to are: a line needs at
# least one end on the hull, so ears, whiskers and tails start from points
# found on its surface.
#
# The ships are our own: cats, mostly, with the dogs as the aliens.
#
# python3 art/ship_model.py

import itertools
import math
import os

# Colour 0 is the model's own colour, then as PART_ in main.c
ENGINE = 1
VENT = 2
TRIM = 3

# How close two faces have to be to flat to have no edge between them
CREASE = 0.999
# The most corners on a face or a detail, as WIRE_MAX_LOOP in ship_model.h
MAX_LOOP = 8
EPS = 1e-6


def sub(a, b):
	return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def cross(a, b):
	return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def norm(a):
	l = math.sqrt(dot(a, a))
	return (a[0] / l, a[1] / l, a[2] / l)


def hull_faces(pts):
	# Every plane through 3 corners with all the others behind it is a face
	faces = []
	for i, j, k in itertools.combinations(range(len(pts)), 3):
		n = cross(sub(pts[j], pts[i]), sub(pts[k], pts[i]))
		if dot(n, n) < EPS:
			continue
		n = norm(n)
		d = dot(n, pts[i])
		side = [dot(n, p) - d for p in pts]
		if all(s <= EPS for s in side):
			pass
		elif all(s >= -EPS for s in side):
			n, d = (-n[0], -n[1], -n[2]), -d
		else:
			continue
		on = frozenset(m for m, p in enumerate(pts) if abs(dot(n, p) - d) < EPS)
		if all(f[2] != on for f in faces):
			faces.append((n, d, on))
	return faces


def face_loop(pts, n, on):
	# The corners on a face in order round its middle
	on = list(on)
	c = [sum(pts[m][a] for m in on) / len(on) for a in range(3)]
	u = norm(sub(pts[on[0]], c))
	v = cross(n, u)
	on.sort(key=lambda m: math.atan2(dot(sub(pts[m], c), v), dot(sub(pts[m], c), u)))
	return on


def face_edges(loop):
	return [tuple(sorted((loop[i], loop[(i + 1) % len(loop)]))) for i in range(len(loop))]


def face_of(faces, p):
	return [i for i, f in enumerate(faces) if abs(dot(f[0], p) - f[1]) < EPS]


def outside(faces, p):
	return any(dot(f[0], p) - f[1] > EPS for f in faces)



def sym(*pts):
	# Corners mirrored left to right, for the many models that are the same both sides
	out = []
	for x, y, z in pts:
		out.append((x, y, z))
		if x:
			out.append((-x, y, z))
	return out


def quad(x0, y0, x1, y1, z):
	# A rectangle across the back, for engines
	return [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)]


def engines(x0, y0, x1, y1, z):
	# A pair of engines, mirrored
	return [
		("right engine", quad(x0, y0, x1, y1, z), True, ENGINE),
		("left engine", quad(-x1, y0, -x0, y1, z), True, ENGINE),
	]


def dodecahedron(inradius):
	# A dodecahedron turned so a face points forwards, along z, with its
	# corners as floats so its faces are found flat, rounded when written
	g = (1 + math.sqrt(5)) / 2
	pts = [(x, y, z) for x in (1, -1) for y in (1, -1) for z in (1, -1)]
	pts += [(0, s / g, t * g) for s in (1, -1) for t in (1, -1)]
	pts += [(s / g, t * g, 0) for s in (1, -1) for t in (1, -1)]
	pts += [(s * g, 0, t / g) for s in (1, -1) for t in (1, -1)]
	# The face round (0, g, 1) turned down onto z
	a = math.atan2(g, 1)
	c, s = math.cos(a), math.sin(a)
	pts = [(x, y * c - z * s, y * s + z * c) for x, y, z in pts]
	k = inradius / max(z for x, y, z in pts)
	return [(x * k, y * k, z * k) for x, y, z in pts]


def drum(n, r, z0, z1):
	# A prism of n sides along z, flat at the top and bottom
	a = [2 * math.pi * (i + 0.5) / n for i in range(n)]
	return [(r * math.cos(t), r * math.sin(t), z) for z in (z1, z0) for t in a]


def thread(n, r, z):
	# Lines round a drum's sides at z, each corner to corner across a face
	a = [2 * math.pi * (i + 0.5) / n for i in range(n)]
	p = [(r * math.cos(t), r * math.sin(t), z) for t in a]
	return [(f"thread {z} {i}", [p[i], p[(i + 1) % n]], False, TRIM) for i in range(n)]


def surface_face(hull, origin, direction):
	# Where a line from origin, outside the hull, along direction meets it, and the face it meets
	best = None
	for i, (n, d, on) in enumerate(hull_faces(hull)):
		if dot(n, direction) < -EPS:
			t = (d - dot(n, origin)) / dot(n, direction)
			if best is None or t > best[0]:
				best = (t, i)
	t, i = best
	return tuple(o + t * v for o, v in zip(origin, direction)), i


def surface(hull, origin, direction):
	return surface_face(hull, origin, direction)[0]


def top_pair(hull, x, z, w):
	# Two points on top, either side of x, on the same face, as far apart as up to w each side
	for k in (1, 0.75, 0.5, 0.3, 0.15):
		a, fa = surface_face(hull, (x - w * k, 1000, z), (0, -1, 0))
		b, fb = surface_face(hull, (x + w * k, 1000, z), (0, -1, 0))
		if fa == fb:
			return a, b
	raise ValueError(f"no face on top at {x}, {z}")


def top(hull, x, z):
	return surface(hull, (x, 1000, z), (0, -1, 0))


def front(hull, x, y):
	return surface(hull, (x, y, 1000), (0, 0, -1))


def back(hull, x, y):
	return surface(hull, (x, y, -1000), (0, 0, 1))


def side(hull, s, y, z):
	return surface(hull, (s * 1000, y, z), (-s, 0, 0))


def ears(hull, x, z, w, h, lean=4, tuft=0):
	# A pointed ear each side on top, w either side of x, h high, leaning back
	out = []
	for s in (1, -1):
		a, b = top_pair(hull, s * x, z, w)
		tip = (s * x, max(a[1], b[1]) + h, z - lean)
		pts = [a, tip, b] if not tuft else [a, (tip[0] + s * 2, tip[1] + tuft, tip[2] - 2), tip, b]
		out.append((f"{'right' if s > 0 else 'left'} ear", pts, False, TRIM))
	return out


def floppy_ears(hull, x, z, w, out_by, drop):
	# An ear each side, hanging down outside the body
	out = []
	for s in (1, -1):
		a, b = top_pair(hull, s * x, z, w)
		p = (s * (x + out_by), a[1] - drop / 3, z - 4)
		q = (s * (x + out_by + 4), a[1] - drop, z - 8)
		out.append((f"{'right' if s > 0 else 'left'} ear", [a, p, q, b], False, TRIM))
	return out


def whiskers(hull, y, z, length, spread=4):
	# Two whiskers each side, from the side of the hull at y, z
	out = []
	for s in (1, -1):
		for k, dy in enumerate((spread / 2, -spread)):
			a = side(hull, s, y - k * 2, z)
			out.append((f"whisker {s} {k}", [a, (a[0] + s * length, a[1] + dy, a[2] + 4)], False, TRIM))
	return out


def nose_whiskers(hull, x, y, length):
	# Two whiskers each side from points on the face at the front
	out = []
	for s in (1, -1):
		for k, dy in enumerate((3, -4)):
			a = front(hull, s * x, y - k * 2)
			out.append((f"whisker {s} {k}", [a, (a[0] + s * length, a[1] + dy, a[2] + 5)], False, TRIM))
	return out


# Each model has its name, colour and the corners of its hull, x right, y up,
# z forwards, and its details: (name, corners, a shape or just lines?, colour).


def build_models():
	m = {}

	# Ours: a broad, forward cat with a gun on its nose, whiskers and ears
	h = sym((0, 8, 80), (0, -12, 72), (48, 0, 56), (116, -6, -4), (72, 20, -40), (108, -10, -40), (0, 24, -40), (32, -20, -40))
	m["wildcat"] = {
		"name": "WILDCAT", "rgb": (255, 255, 255), "hull": h,
		"details": [
			("right engine", [(14, 10, -40), (50, 8, -40), (50, -10, -40), (14, -12, -40)], True, ENGINE),
			("left engine", [(-50, 8, -40), (-14, 10, -40), (-14, -12, -40), (-50, -10, -40)], True, ENGINE),
			("right vent", [(80, 8, -40), (92, 2, -40), (80, -4, -40)], True, VENT),
			("left vent", [(-80, 8, -40), (-92, 2, -40), (-80, -4, -40)], True, VENT),
			("gun", [(0, -2, 76), (0, -2, 92)], False, TRIM),
		] + whiskers(h, 0, 52, 34) + ears(h, 30, -24, 7, 16),
	}

	# An octagonal drum, a spool of thread, with the slot on the end at the front
	m["spool"] = {
		"name": "SPOOL STATION", "rgb": (255, 255, 255),
		"hull": drum(8, 420, -400, 400),
		"details": [
			("slot", [(-100, 30, 400), (100, 30, 400), (100, -30, 400), (-100, -30, 400)], True, TRIM),
		] + thread(8, 420, -200) + thread(8, 420, 0) + thread(8, 420, 200),
	}

	# A ball of yarn: a dodecahedron, as big as the spool, the slot on the face at the front
	m["yarn"] = {
		"name": "YARN BALL STATION", "rgb": (255, 255, 255),
		"hull": dodecahedron(450),
		"details": [
			("slot", [(-100, 30, 450), (100, 30, 450), (100, -30, 450), (-100, -30, 450)], True, TRIM),
		],
	}

	# A pointed body with four fins at the back
	m["missile"] = {
		"name": "MISSILE", "rgb": (255, 73, 73),
		"hull": [
			(0, 0, 68),
			(8, 8, 36), (-8, 8, 36), (-8, -8, 36), (8, -8, 36),
			(8, 8, -44), (-8, 8, -44), (-8, -8, -44), (8, -8, -44),
		],
		"details": [
			(f"fin {sx} {sy}", [(sx * 8, sy * 8, -20), (sx * 20, sy * 20, -44), (sx * 8, sy * 8, -44)], False, ENGINE)
			for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1))
		],
	}

	# Light fighters
	h = sym((0, -2, 40), (56, -8, -24), (18, 10, -24), (0, -14, -24))
	m["kit"] = {"name": "KIT", "rgb": (255, 255, 0), "hull": h,
		"details": [("engine", quad(-10, 4, 10, -6, -24), True, ENGINE)] + ears(h, 12, -12, 4, 10)}
	h = sym((0, 0, 46), (62, -2, -20), (20, 8, -22), (24, -10, -22))
	m["moggy"] = {"name": "MOGGY", "rgb": (146, 255, 0), "hull": h,
		"details": engines(4, 3, 12, -6, -22) + ears(h, 12, -10, 4, 10)}
	h = sym((0, 4, 34), (30, -6, -16), (12, 10, -16), (0, -12, -12))
	m["mouser"] = {"name": "MOUSER", "rgb": (146, 109, 255), "hull": h, "details": whiskers(h, 0, 16, 18, 3)}

	# The police
	h = sym((0, 2, 72), (46, -4, -20), (16, 14, -24), (24, -12, -24))
	m["tomcat"] = {"name": "TOMCAT", "rgb": (0, 219, 255), "hull": h,
		"details": engines(4, 6, 12, -6, -24) + ears(h, 10, -10, 4, 12)}

	# All-rounders
	h = sym((0, 0, 66), (60, -6, -30), (26, 10, -34), (30, -10, -34))
	m["ocelot"] = {"name": "OCELOT", "rgb": (0, 255, 0), "hull": h,
		"details": engines(6, 4, 20, -6, -34) + ears(h, 16, -20, 4, 12)}
	h = sym((0, 0, 92), (72, -2, -10), (0, 16, -46), (0, -16, -46), (30, 8, -46), (30, -8, -46))
	m["serval"] = {"name": "SERVAL", "rgb": (255, 146, 0), "hull": h,
		"details": engines(6, 4, 20, -4, -46) + ears(h, 16, -32, 5, 24, 8)}
	h = sym((0, 10, 40), (16, -6, 40), (36, 4, -6), (30, -12, -6), (24, 12, -40), (24, -10, -40))
	m["tabby"] = {"name": "TABBY", "rgb": (182, 182, 182), "hull": h,
		"details": engines(4, 4, 16, -4, -40) + nose_whiskers(h, 5, -1, 24) + ears(h, 12, -24, 4, 10)}
	# A Manx has no tail
	h = sym((16, 4, 48), (16, -6, 48), (60, 0, 0), (36, 12, -36), (44, -10, -36))
	m["manx"] = {"name": "MANX", "rgb": (255, 182, 0), "hull": h,
		"details": engines(8, 4, 22, -6, -36) + [("gun", [(0, -1, 48), (0, -1, 62)], False, TRIM)] + ears(h, 22, -18, 5, 10)}

	# Heavy fighters: the lynx with tufted ears, the caracal with long ones
	h = sym((14, 6, 72), (14, -6, 72), (50, 10, 20), (66, -2, -6), (38, 12, -44), (44, -10, -44), (0, -14, -44))
	m["lynx"] = {"name": "LYNX", "rgb": (219, 109, 255), "hull": h,
		"details": [("engine", [(-14, 4, -44), (14, 4, -44), (14, -6, -44), (-14, -6, -44)], True, ENGINE)] + ears(h, 24, -16, 5, 14, 4, 8)}
	h = sym((0, 0, 104), (34, -8, 10), (28, -8, -50), (14, 14, -40), (0, -14, -44))
	m["caracal"] = {"name": "CARACAL", "rgb": (255, 109, 182), "hull": h, "details": ears(h, 6, -24, 2, 26, 10)}

	# Traders: slow, big and soft looking. The Persian has a flat face
	h = sym((10, 4, 62), (10, -8, 62), (56, 0, 0), (40, 10, -40), (30, -18, -40))
	m["siamese"] = {"name": "SIAMESE", "rgb": (0, 146, 219), "hull": h,
		"details": engines(6, 4, 20, -8, -40) + ears(h, 18, -20, 4, 12)}
	h = sym((24, 20, 200), (24, -24, 200), (90, 10, 40), (96, -30, 0), (60, 40, -110), (70, -34, -110))
	m["ragdoll"] = {"name": "RAGDOLL", "rgb": (255, 73, 73), "hull": h,
		"details": engines(10, 10, 30, -10, -110) + floppy_ears(h, 30, -50, 8, 30, 36)}
	h = sym((20, 16, 92), (24, -16, 92), (42, 24, -40), (44, -22, -60), (30, 20, -98), (36, -18, -98))
	m["persian"] = {"name": "PERSIAN", "rgb": (109, 146, 255), "hull": h,
		"details": engines(6, 6, 20, -6, -98) + nose_whiskers(h, 10, -4, 30)}
	# The biggest, with fangs
	h = sym((20, 24, 240), (26, -20, 240), (70, 40, 60), (76, -36, 40), (56, 56, -94), (66, -44, -94))
	fangs = []
	for s in (1, -1):
		a, b = front(h, s * 8, -12), front(h, s * 16, -12)
		fangs.append((f"fang {s}", [a, (s * 12, -52, 250), b], False, TRIM))
	m["sabretooth"] = {"name": "SABRETOOTH", "rgb": (0, 182, 109), "hull": h,
		"details": engines(10, 20, 30, -30, -94) + fangs}

	# Specials
	h = sym((0, 0, 88), (40, -10, 20), (46, -4, -40), (18, 16, -30), (0, -14, -40))
	m["panther"] = {"name": "PANTHER", "rgb": (255, 0, 255), "hull": h, "details": ears(h, 10, -18, 3, 12)}
	h = sym((0, 0, 70), (40, -4, -30), (14, 14, -38), (20, -12, -40))
	m["jaguar"] = {"name": "JAGUAR", "rgb": (146, 146, 146), "hull": h, "details": ears(h, 8, -20, 3, 10)}

	# Unarmed: a little craft with a flap at the back, and a cat carrier with
	# a handle on top and bars across the front
	h = sym((0, 0, 34), (14, 14, 8), (14, -14, 8), (18, 18, -26), (18, -18, -26))
	m["catflap"] = {"name": "CATFLAP", "rgb": (255, 219, 109), "hull": h,
		"details": [("flap", quad(-10, 12, 10, -8, -26), True, TRIM)]}
	h = sym((26, 12, 30), (26, -10, 30), (28, 14, -26), (28, -10, -26))
	a, b = top_pair(h, 0, 4, 8)
	bars = [(f"bar {x}", [front(h, x, 8), front(h, x, -6)], False, TRIM) for x in (-12, -4, 4, 12)]
	m["carrier"] = {"name": "CARRIER", "rgb": (182, 219, 109), "hull": h,
		"details": engines(6, 4, 20, -4, -26) + bars + [("handle", [a, (a[0], a[1] + 10, 4), (b[0], b[1] + 10, 4), b], False, TRIM)]}

	# The aliens: the hound, with floppy ears and a tail, launches pups
	h = sym((14, 10, 110), (14, -8, 110), (60, 30, 0), (70, -24, -20), (44, 40, -80), (52, -30, -80))
	m["hound"] = {"name": "HOUND", "rgb": (182, 0, 255), "hull": h,
		"details": floppy_ears(h, 36, -30, 8, 34, 50) + [("tail", [back(h, 0, 20), (0, 44, -110), (0, 64, -100)], False, TRIM)]}
	h = sym((6, 4, 34), (6, -6, 34), (28, 12, -24), (30, -12, -24))
	m["pup"] = {"name": "PUP", "rgb": (255, 109, 255), "hull": h,
		"details": floppy_ears(h, 12, -6, 3, 12, 16) + [("tail", [back(h, 0, 4), (0, 18, -40)], False, TRIM)]}

	m["escapepod"] = {
		"name": "ESCAPE POD", "rgb": (255, 146, 146),
		"hull": [(0, 0, 30), (12, 0, -10), (-12, 0, -10), (0, 12, -10), (0, -6, -10)],
		"details": [],
	}
	# A tin, on its side
	m["canister"] = {
		"name": "CARGO CANISTER", "rgb": (219, 219, 219),
		"hull": [(x, round(22 * math.cos(math.pi * k / 3 + math.pi / 6)), round(22 * math.sin(math.pi * k / 3 + math.pi / 6))) for x in (24, -24) for k in range(6)],
		"details": [],
	}
	m["asteroid"] = {
		"name": "ASTEROID", "rgb": (146, 109, 73),
		"hull": [(0, 80, 0), (0, -72, 10), (76, 6, 0), (-80, 0, 8), (10, 0, 84), (-6, 4, -78),
			(46, 46, 40), (-40, 50, -44), (50, -44, -40), (-46, -40, 46), (44, -10, 50), (-50, 30, 30)],
		"details": [],
	}
	return m


MODELS = build_models()

# The ships that fly round the station, in this order
SHIPS = ["kit", "tomcat", "ocelot", "serval", "tabby", "moggy", "manx", "wildcat", "lynx", "ragdoll",
	"sabretooth", "persian", "caracal", "siamese", "panther", "jaguar", "catflap", "carrier", "mouser",
	"hound", "pup", "escapepod", "canister", "asteroid"]

def make_model(hull, details):
	verts = list(hull)
	faces = hull_faces(hull)
	loops = [face_loop(hull, n, on) for n, d, on in faces]
	edges = {}
	for fi, loop in enumerate(loops):
		assert len(loop) <= MAX_LOOP
		for e in face_edges(loop):
			edges.setdefault(e, []).append(fi)
	out_edges = []
	for (a, b), fs in sorted(edges.items()):
		assert len(fs) == 2, (a, b, fs)
		# Faces that are all but flat to each other are one face with a slight bend, so no edge
		if dot(faces[fs[0]][0], faces[fs[1]][0]) > CREASE:
			continue
		out_edges.append((a, b, fs[0], fs[1], 0))

	polys = []
	for name, corners, shape, colour in details:
		idx = []
		for p in corners:
			if p not in verts:
				verts.append(p)
			idx.append(verts.index(p))
		# The faces the corners on the hull share, such as the two either side of the gun.
		# Corners sticking out, such as the tips of fins, are left out.
		on = [set(face_of(faces, p)) for p in corners if face_of(faces, p) and not outside(faces, p)]
		fs = sorted(set.intersection(*on))
		assert 1 <= len(fs) <= 2, (name, fs)
		f0, f1 = fs[0], fs[-1]
		pairs = list(zip(idx, idx[1:])) + ([(idx[-1], idx[0])] if shape else [])
		for a, b in pairs:
			out_edges.append((a, b, f0, f1, colour))
		if shape:
			assert f0 == f1 and len(idx) <= MAX_LOOP
			polys.append((f0, colour, idx))
	radius = max(math.sqrt(dot(p, p)) for p in verts)
	return verts, faces, loops, out_edges, polys, radius


def emit_model(out, name, m):
	hull, details = m["hull"], m["details"]
	verts, faces, loops, edges, polys, radius = make_model(hull, details)
	out += [f"// {name}", f"static const WireVertex_t _{name}_vertices[{len(verts)}] = {{"]
	out += [f"\t{{ {round(x)}, {round(y)}, {round(z)} }}," for x, y, z in verts]
	out += ["};", "", f"static const WireFace_t _{name}_faces[{len(faces)}] = {{"]
	for (n, d, on), loop in zip(faces, loops):
		out.append(f"\t{{ {n[0]:.4f}f, {n[1]:.4f}f, {n[2]:.4f}f, {len(loop)}, {{ {', '.join(map(str, loop))} }} }},")
	out += ["};", "", f"static const WireEdge_t _{name}_edges[{len(edges)}] = {{"]
	out += [f"\t{{ {a}, {b}, {f0}, {f1}, {c} }}," for a, b, f0, f1, c in edges]
	out += ["};", ""]
	if polys:
		out += [f"static const WirePoly_t _{name}_polys[{len(polys)}] = {{"]
		out += [f"\t{{ {f}, {c}, {len(idx)}, {{ {', '.join(map(str, idx))} }} }}," for f, c, idx in polys]
		out += ["};", ""]
	out += [
		f"const WireModel_t model_{name} = {{",
		f"\t_{name}_vertices, _{name}_faces, _{name}_edges, {f'_{name}_polys' if polys else 'NULL'},",
		f"\t{len(verts)}, {len(hull)}, {len(faces)}, {len(edges)}, {len(polys)}, {radius:.1f}f,",
		f'\t"{m["name"]}", {{ {m["rgb"][0]}, {m["rgb"][1]}, {m["rgb"][2]} }}',
		"};",
		"",
	]
	print(f"{name}: {len(verts)} corners, {len(faces)} faces, {len(edges)} edges, {len(polys)} shapes")


def main():
	out = [
		"// Generated by art/ship_model.py, edit that and run it again",
		'#include "ship_model.h"',
		"",
	]
	for name, m in MODELS.items():
		emit_model(out, name, m)
	out += [f'_Static_assert(MODEL_SHIP_COUNT == {len(SHIPS)}, "MODEL_SHIP_COUNT in ship_model.h");', ""]
	out += ["const WireModel_t* const model_ships[MODEL_SHIP_COUNT] = {"]
	out += [f"\t&model_{name}," for name in SHIPS]
	out += ["};", ""]
	path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "ship_model.c")
	with open(path, "w") as f:
		f.write("\n".join(out))


if __name__ == "__main__":
	main()
