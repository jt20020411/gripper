// 1. C++ 标准库
#include <new>
#include <memory>
#include <vector>
#include <algorithm>
#include <string>

// 2. ROS 2 核心库
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/int32.hpp>

// 3. 第三方库
#include <libserial/SerialPort.h>

using namespace LibSerial;

class HiwonderGripper : public rclcpp::Node
{
public:
    HiwonderGripper() : Node("hiwonder_gripper_driver")
    {
        this->declare_parameter<std::string>("port", "/dev/ttyUSB0");
        this->declare_parameter<int>("baud_rate", 115200);
        this->declare_parameter<int>("servo_id", 10);

        std::string port_name = this->get_parameter("port").as_string();
        servo_id_ = (uint8_t)this->get_parameter("servo_id").as_int();

        try {
            serial_port_.Open(port_name);
            serial_port_.SetBaudRate(BaudRate::BAUD_115200);
            serial_port_.SetCharacterSize(CharacterSize::CHAR_SIZE_8);
            serial_port_.SetParity(Parity::PARITY_NONE);
            serial_port_.SetStopBits(StopBits::STOP_BITS_1);
            RCLCPP_INFO(this->get_logger(), "✅ 串口打开成功: %s", port_name.c_str());
        } catch (...) {
            RCLCPP_ERROR(this->get_logger(), "❌ 串口打开失败! 请确认: 1.USB已插好 2.执行了 sudo chmod 777 %s", port_name.c_str());
            return;
        }

        sub_ = this->create_subscription<std_msgs::msg::Int32>(
            "/gripper_cmd", 10, std::bind(&HiwonderGripper::command_callback, this, std::placeholders::_1));
        
        RCLCPP_INFO(this->get_logger(), "🚀 节点已就绪，等待指令...");
    }

    ~HiwonderGripper() {
        if(serial_port_.IsOpen()) serial_port_.Close();
    }

private:
    void command_callback(const std_msgs::msg::Int32::SharedPtr msg)
    {
        int pos = std::clamp(msg->data, 0, 1000);
        RCLCPP_INFO(this->get_logger(), "执行指令 -> 位置: %d", pos);
        send_servo_packet(servo_id_, pos, 500);
    }

    void send_servo_packet(uint8_t id, uint16_t position, uint16_t time)
    {
        if (!serial_port_.IsOpen()) return;
        std::vector<uint8_t> buf;
        buf.push_back(0x55); buf.push_back(0x55); buf.push_back(id);
        buf.push_back(7);    buf.push_back(1);
        buf.push_back((uint8_t)(position & 0xFF));
        buf.push_back((uint8_t)((position >> 8) & 0xFF));
        buf.push_back((uint8_t)(time & 0xFF));
        buf.push_back((uint8_t)((time >> 8) & 0xFF));
        
        uint32_t sum = 0;
        for (size_t i = 2; i < buf.size(); ++i) sum += buf[i];
        buf.push_back((uint8_t)(~sum));
        serial_port_.Write(buf);
    }

    LibSerial::SerialPort serial_port_;
    rclcpp::Subscription<std_msgs::msg::Int32>::SharedPtr sub_;
    uint8_t servo_id_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<HiwonderGripper>());
    rclcpp::shutdown();
    return 0;
}