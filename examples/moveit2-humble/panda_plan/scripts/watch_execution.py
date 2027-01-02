"""Observe one Panda joint without sending commands. ROS 2 Humble."""
import csv
import math
import sys


def sample(msg, joint):
    if joint not in msg.joint_names:
        raise ValueError(f'{joint} missing from {list(msg.joint_names)}')
    i = msg.joint_names.index(joint)

    def read(*fields):
        for field in fields:
            point = getattr(msg, field, None)
            if point is not None and len(point.positions) > i:
                return point.positions[i]
        return math.nan

    stamp = msg.header.stamp
    return (stamp.sec * 10**9 + stamp.nanosec,
            read('reference', 'desired'), read('feedback', 'actual'),
            read('output'), read('error'))


def main():
    import rclpy
    from control_msgs.msg import JointTrajectoryControllerState
    from rclpy.qos import qos_profile_sensor_data

    rclpy.init()
    node = rclpy.create_node('watch_execution')
    joint = node.declare_parameter('joint', 'panda_joint1').value
    topic = node.declare_parameter('topic', '/panda_arm_controller/controller_state').value
    start = None
    writer = csv.writer(sys.stdout, lineterminator='\n')
    writer.writerow(['elapsed_s', 'reference_rad', 'feedback_rad', 'output_rad', 'error_rad'])

    def receive(msg):
        nonlocal start
        stamp, *values = sample(msg, joint)
        if start is None:
            start = stamp
        writer.writerow([f'{(stamp-start)*1e-9:.6f}', *values])
        sys.stdout.flush()

    node.create_subscription(JointTrajectoryControllerState, topic, receive, qos_profile_sensor_data)
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
