"""Run only with the isolated wheel_demo simulation, never alongside real drivers."""
from time import monotonic
import rclpy
from geometry_msgs.msg import Twist
from sensor_msgs.msg import Imu


def main():
    rclpy.init()
    node = rclpy.create_node('wheel_demo_synthetic_turn')
    cmd = node.create_publisher(Twist, '/cmd_vel', 1)
    imu = node.create_publisher(Imu, '/imu/data', 5)
    start = monotonic()
    count = 0

    def tick():
        nonlocal count
        t = monotonic() - start
        turning = 2.0 <= t < 12.0
        if count % 5 == 0:
            twist = Twist()
            twist.angular.z = 0.65 if turning else 0.0
            cmd.publish(twist)
        count += 1
        msg = Imu()
        msg.header.frame_id = 'base_link'
        msg.header.stamp = node.get_clock().now().to_msg()
        msg.orientation_covariance[0] = -1.0
        msg.linear_acceleration_covariance[0] = -1.0
        msg.angular_velocity.z = 0.62 if turning else 0.0
        msg.angular_velocity_covariance = [0.0004, 0., 0., 0., 0.0004, 0., 0., 0., 0.0004]
        imu.publish(msg)

    node.create_timer(0.01, tick)
    try:
        while rclpy.ok() and monotonic() - start < 14.0:
            rclpy.spin_once(node, timeout_sec=0.05)
    finally:
        if rclpy.ok():
            cmd.publish(Twist())
        node.destroy_node()
        rclpy.try_shutdown()


if __name__ == '__main__':
    main()
