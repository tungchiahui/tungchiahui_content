from pathlib import Path
import xacro
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():
    root = Path(get_package_share_directory('wheel_demo'))
    xml = xacro.process_file(str(root / 'urdf/base.urdf.xacro')).toxml()
    config = str(root / 'config/fusion.yaml')

    def spawn(name):
        return Node(package='controller_manager', executable='spawner',
                    arguments=[name, '-c', '/controller_manager',
                               '--controller-manager-timeout', '60'],
                    output='screen')

    return LaunchDescription([
        Node(package='robot_state_publisher', executable='robot_state_publisher',
             parameters=[{'robot_description': ParameterValue(xml, value_type=str)}]),
        Node(package='controller_manager', executable='ros2_control_node',
             parameters=[config], output='screen',
             remappings=[('~/robot_description', '/robot_description')]),
        spawn('joint_state_broadcaster'),
        spawn('mecanum'),
        spawn('wheel_odom'),
        Node(package='robot_localization', executable='ekf_node',
             name='ekf_filter_node', output='screen',
             parameters=[str(root / 'config/ekf.yaml')]),
    ])
