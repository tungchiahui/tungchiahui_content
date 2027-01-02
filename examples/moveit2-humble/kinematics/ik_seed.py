import rclpy
from moveit_msgs.srv import GetPositionFK, GetPositionIK
from moveit_msgs.msg import RobotState

names = [f'panda_joint{i}' for i in range(1, 8)]
ready = [0., -0.785, 0., -2.356, 0., 1.571, 0.785]

def state(q):
    s = RobotState()
    s.is_diff = True
    s.joint_state.name = names
    s.joint_state.position = q
    return s

def call(node, client, request):
    if not client.wait_for_service(timeout_sec=5.0):
        raise RuntimeError('Start the Panda demo first')
    future = client.call_async(request)
    rclpy.spin_until_future_complete(node, future, timeout_sec=8.0)
    if not future.done():
        raise RuntimeError('Service timed out')
    return future.result()

def run(node):
    fk = node.create_client(GetPositionFK, '/compute_fk')
    ik = node.create_client(GetPositionIK, '/compute_ik')

    def poses(s):
        req = GetPositionFK.Request()
        req.header.frame_id = 'panda_link0'
        req.fk_link_names = ['panda_link8', 'panda_link4']
        req.robot_state = s
        res = call(node, fk, req)
        if res.error_code.val != 1:
            raise RuntimeError(f'FK failed: {res.error_code.val}')
        return res.pose_stamped

    goal = poses(state(ready))[0]
    print('goal:', goal.pose)
    for delta in (-0.4, 0.4):
        seed = ready.copy()
        seed[2] += delta
        req = GetPositionIK.Request()
        x = req.ik_request
        x.group_name = 'panda_arm'
        x.ik_link_name = 'panda_link8'
        x.pose_stamped = goal
        x.robot_state = state(seed)
        x.timeout.sec = 1
        x.avoid_collisions = False  # Geometry only. No execution.
        res = call(node, ik, req)
        print('seed joint3:', delta, 'code:', res.error_code.val)
        if res.error_code.val != 1:
            continue
        js = res.solution.joint_state
        by_name = dict(zip(js.name, js.position))
        print('q rad:', [round(by_name[n], 5) for n in names])
        tip, elbow = poses(res.solution)
        print('tip:', tip.pose)
        print('link4 mm:', [round(v * 1000, 3) for v in
              (elbow.pose.position.x, elbow.pose.position.y, elbow.pose.position.z)])

if __name__ == '__main__':
    rclpy.init()
    node = rclpy.create_node('panda_ik_seed')
    try:
        run(node)
    finally:
        node.destroy_node()
        rclpy.shutdown()
