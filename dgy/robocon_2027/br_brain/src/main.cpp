#include "br_brain/adapters/brain_node.h"






/*

循环中
仲裁层决断当前任务 任务基类执行


事件来源:订阅/event 话题std_msgs/String
节拍/频率 10ms 仲裁器更新频率


br_brain源码纯cpp 仅有此文件连接ros2与决策


gazebo清理
killall -9 gzserver gzclient
killall -9 gzserver gzclient 2>/dev/null
ps aux | grep -E "gz[s]erver|gz[c]lient"    # 应该无输出
若有残留物
ls /dev/shm
rm /dev/shm/sem.fastrtps_* /dev/shm/fastrtps_* 2>/dev/null
ros2 daemon stop


debug消息
ros2 topic pub /debug std_msgs/msg/String "{data: debug}" --once


ros2 topic pub /event std_msgs/msg/String "{data: start}" --once
ros2 topic pub /event std_msgs/msg/String "{data: buzzer}" --once


ros2 topic pub /spot_info br_brain/msg/SpotState "{spot: 3, build_state: 2}" --once    
ros2 topic pub /spot_info br_brain/msg/SpotState "{spot: 200, build_state: 1}" --once   



*/






int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);                       //初始化ROS2底层
    rclcpp::spin(std::make_shared<BrainNode>());  //构造节点并进入执行器循环 阻塞至Ctrl+C
    rclcpp::shutdown();
    return 0;
}

