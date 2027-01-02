import sys
import xml.etree.ElementTree as ET
import numpy as np
from scipy.optimize import least_squares
from scipy.spatial.transform import Rotation as R

robot = ET.parse(sys.argv[1]).getroot()
chain = []
for i in range(1, 9):
    joint = robot.find(f"./joint[@name='panda_joint{i}']")
    origin = joint.find('origin')
    T = np.eye(4)
    T[:3, 3] = np.fromstring(origin.get('xyz'), sep=' ')
    T[:3, :3] = R.from_euler('xyz', np.fromstring(origin.get('rpy'), sep=' ')).as_matrix()
    chain.append((T, np.fromstring(joint.find('axis').get('xyz'), sep=' ')))

def fk(q):
    T = np.eye(4)
    for i, (offset, axis) in enumerate(chain):
        T = T @ offset
        if i < 7:
            T[:3, :3] = T[:3, :3] @ R.from_rotvec(q[i] * axis).as_matrix()
        if i == 3:
            elbow = T[:3, 3].copy()
    return T, elbow

ready = np.array([0, -0.785, 0, -2.356, 0, 1.571, 0.785])
goal, elbow0 = fk(ready)

def error(q):
    T, _ = fk(q)
    rot = R.from_matrix(goal[:3, :3].T @ T[:3, :3]).as_rotvec()
    return np.r_[T[:3, 3] - goal[:3, 3], rot]

for delta in (-0.4, 0.4):
    seed = ready.copy()
    seed[2] += delta
    q = least_squares(error, seed, gtol=1e-12).x
    err = error(q)
    assert np.linalg.norm(err) < 1e-7
    print('q rad:', q.round(5))
    print('tip mm:', (1000 * fk(q)[0][:3, 3]).round(3))
    print('link4 mm:', (1000 * fk(q)[1]).round(3))
    print('errors m, rad:', np.linalg.norm(err[:3]), np.linalg.norm(err[3:]))
