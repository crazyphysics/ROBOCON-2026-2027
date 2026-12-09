#include "br_brain/adapters/input_adapters/sensor_input.h"






void SensorInputAdapter::Init(rclcpp::Node* node, WorldModel* world_model)
{

    this->world_model = world_model;


    //订阅话题
    this->odom_sub = node->create_subscription<nav_msgs::msg::Odometry>(
        "/odom", 10,
        std::bind(&SensorInputAdapter::OnOdom, this, std::placeholders::_1)
    );

    this->amcl_sub = node->create_subscription<geometry_msgs::msg::PoseWithCovarianceStamped>(
        "/amcl_pose", 10,
        std::bind(&SensorInputAdapter::OnAmcl, this, std::placeholders::_1)
    );


    this->scan_sub = node->create_subscription<sensor_msgs::msg::LaserScan>(
        "/scan", 10,
        std::bind(&SensorInputAdapter::OnScan, this, std::placeholders::_1)
    );









}






void SensorInputAdapter::OnOdom(const nav_msgs::msg::Odometry::SharedPtr msg)
{
    this->world_model->odom_x = msg->pose.pose.position.x;
    this->world_model->odom_y = msg->pose.pose.position.y;

    //朝向: 四元数转yaw 地面机器人只关心绕竖直轴的旋转
    const auto& q = msg->pose.pose.orientation;
    this->world_model->odom_yaw = std::atan2(2.0 * (q.w * q.z + q.x * q.y), 1.0 - 2.0 * (q.y * q.y + q.z * q.z));
        
}



void SensorInputAdapter::OnAmcl(const geometry_msgs::msg::PoseWithCovarianceStamped::SharedPtr msg)
{

    const auto& p = msg->pose.pose.position;
    const auto& q = msg->pose.pose.orientation;
    const double yaw = std::atan2(2.0 * (q.w * q.z + q.x * q.y),  1.0 - 2.0 * (q.y * q.y + q.z * q.z));
    this->world_model->UpdateCorrection(p.x, p.y, yaw);


}




void SensorInputAdapter::OnScan(const sensor_msgs::msg::LaserScan::SharedPtr msg)
{

    this->world_model->scan_angle_min = msg->angle_min;
    this->world_model->scan_angle_increment = msg->angle_increment;


    for(size_t i = 0; i < msg->ranges.size() && i < WorldModel::SCAN_BEAM_COUNT; i++)
    {
        this->world_model->scan_ranges[i] = msg->ranges[i];
        if(msg->ranges[i] == -1)
        {
            this->world_model->scan_ranges[i] = std::numeric_limits<double>::infinity();
        }
    }

    this->world_model->scan_stamp_s = rclcpp::Time(msg->header.stamp).seconds();
    this->world_model->UpdateDynamicLayer();



}