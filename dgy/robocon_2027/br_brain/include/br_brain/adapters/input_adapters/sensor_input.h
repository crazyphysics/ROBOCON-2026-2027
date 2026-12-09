#pragma once



/*
ROS2输入适配器

传感器部分




*/



#include "br_brain/world_model.h"






//ROS2的头文件
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include "nav_msgs/msg/odometry.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"
#include "geometry_msgs/msg/pose_with_covariance_stamped.hpp"









class SensorInputAdapter
{
public:
    SensorInputAdapter() = default;
    void Init(rclcpp::Node* node, WorldModel* world_model);

private:
    void OnOdom(const nav_msgs::msg::Odometry::SharedPtr msg);
    void OnAmcl(const geometry_msgs::msg::PoseWithCovarianceStamped::SharedPtr msg);
    void OnScan(const sensor_msgs::msg::LaserScan::SharedPtr msg);

    WorldModel* world_model = nullptr;
    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr odom_sub;
    rclcpp::Subscription<geometry_msgs::msg::PoseWithCovarianceStamped>::SharedPtr amcl_sub;
    rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr scan_sub;
};








