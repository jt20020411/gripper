// 1. C++ 标准库
#include <new>
#include <memory>
#include <iostream>
#include <cstdio>

// 2. ROS 2 核心库
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/int32.hpp>

// 3. 系统底层库
#include <termios.h>
#include <unistd.h>

class KeyboardCtrl : public rclcpp::Node
{
public:
    KeyboardCtrl() : Node("gripper_keyboard_ctrl")
    {
        pub_ = this->create_publisher<std_msgs::msg::Int32>("/gripper_cmd", 10);
        RCLCPP_INFO(this->get_logger(), "键盘控制已启动！");
        RCLCPP_INFO(this->get_logger(), "按 [上键 ↑] -> 张开 (200)");
        RCLCPP_INFO(this->get_logger(), "按 [下键 ↓] -> 抓紧 (500)");
        RCLCPP_INFO(this->get_logger(), "按 [Ctrl+C] 退出");
    }

    void run_loop()
    {
        while (rclcpp::ok())
        {
            int c = get_key();
            int target_pos = -1;

            if (c == 'A') {
                target_pos = 200;
                RCLCPP_INFO(this->get_logger(), "发送: 200 (张开)");
            } 
            else if (c == 'B') {
                target_pos = 500;
                RCLCPP_INFO(this->get_logger(), "发送: 500 (抓紧)");
            }

            if (target_pos != -1)
            {
                auto msg = std_msgs::msg::Int32();
                msg.data = target_pos;
                pub_->publish(msg);
            }
        }
    }

private:
    rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr pub_;

    int get_key()
    {
        int c = 0;
        struct termios old_settings, new_settings;
        tcgetattr(STDIN_FILENO, &old_settings);
        new_settings = old_settings;
        new_settings.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &new_settings);

        c = getchar();
        if (c == 27) { 
            getchar(); 
            c = getchar(); 
        }

        tcsetattr(STDIN_FILENO, TCSANOW, &old_settings);
        return c;
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<KeyboardCtrl>();
    node->run_loop();
    rclcpp::shutdown();
    return 0;
}