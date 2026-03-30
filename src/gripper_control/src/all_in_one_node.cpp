// 1. C++ 标准库 (必须在最前)
#include <new>
#include <memory>
#include <vector>
#include <thread>
#include <iostream>
#include <chrono>
#include <string>
#include <cstdio>

// 2. ROS 2 核心库
#include <rclcpp/rclcpp.hpp>

// 3. 系统与第三方库 (必须在最后)
#include <libserial/SerialPort.h>
#include <termios.h>
#include <unistd.h>

using namespace LibSerial;

class AllInOneGripper : public rclcpp::Node
{
public:
    AllInOneGripper() : Node("all_in_one_gripper")
    {
        init_serial();
        keyboard_thread_ = std::thread(&AllInOneGripper::key_loop, this);
        
        RCLCPP_INFO(this->get_logger(), "========================================");
        RCLCPP_INFO(this->get_logger(), "  超级终端模式已启动 (C++ Multi-thread)");
        RCLCPP_INFO(this->get_logger(), "  按 [↑ 上键] -> 张开 (200)");
        RCLCPP_INFO(this->get_logger(), "  按 [↓ 下键] -> 抓紧 (500)");
        RCLCPP_INFO(this->get_logger(), "  按 [Ctrl+C] 退出");
        RCLCPP_INFO(this->get_logger(), "========================================");
    }

    ~AllInOneGripper()
    {
        if(keyboard_thread_.joinable()) keyboard_thread_.detach();
        if(serial_port_.IsOpen()) serial_port_.Close();
    }

private:
    void init_serial()
    {
        std::string port = "/dev/ttyUSB0";
        try {
            serial_port_.Open(port);
            serial_port_.SetBaudRate(BaudRate::BAUD_115200);
            serial_port_.SetCharacterSize(CharacterSize::CHAR_SIZE_8);
            serial_port_.SetParity(Parity::PARITY_NONE);
            serial_port_.SetStopBits(StopBits::STOP_BITS_1);
        } catch (...) {
            RCLCPP_ERROR(this->get_logger(), "串口打开失败！请确认权限: sudo chmod 777 %s", port.c_str());
        }
    }

    void key_loop()
    {
        while (rclcpp::ok())
        {
            int c = get_key(); 
            if (c == 'A') {
                RCLCPP_INFO(this->get_logger(), "指令 -> 张开 (200)");
                send_cmd(10, 200, 500);
            } 
            else if (c == 'B') {
                RCLCPP_INFO(this->get_logger(), "指令 -> 抓紧 (500)");
                send_cmd(10, 500, 500);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }

    void send_cmd(uint8_t id, uint16_t pos, uint16_t time)
    {
        if(!serial_port_.IsOpen()) return;
        std::vector<uint8_t> buf = {0x55, 0x55, id, 7, 1};
        buf.push_back(pos & 0xFF); buf.push_back((pos >> 8) & 0xFF);
        buf.push_back(time & 0xFF); buf.push_back((time >> 8) & 0xFF);
        uint32_t sum = 0;
        for(size_t i=2; i<buf.size(); i++) sum += buf[i];
        buf.push_back((uint8_t)(~sum));
        serial_port_.Write(buf);
    }

    int get_key()
    {
        int c = 0;
        struct termios old_s, new_s;
        tcgetattr(STDIN_FILENO, &old_s);
        new_s = old_s;
        new_s.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &new_s);
        c = getchar();
        if (c == 27) { getchar(); c = getchar(); }
        tcsetattr(STDIN_FILENO, TCSANOW, &old_s);
        return c;
    }

    LibSerial::SerialPort serial_port_;
    std::thread keyboard_thread_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<AllInOneGripper>());
    rclcpp::shutdown();
    return 0;
}