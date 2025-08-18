/*************************************************************************
    > File Name: Serial.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-09-26
 ************************************************************************/

#include <iostream>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/select.h>

#include "Serial.h"
#include "Log_Message.h"

using namespace std;

Serial::Serial()
{
	fd = -1;
}
Serial::~Serial()
{
	closeSerial();
}

bool Serial::openSerial(const char *path)
{
	fd = open(path, O_RDWR | O_NOCTTY);
	if(fd < 0){
		log_message(ERROR, "Open %s: %s", path, strerror(errno));
		return false;
	}
	portname = path;
	return true;
}
bool Serial::setSerial(speed_t speed)
{
	if(fd < 0){
		log_message(ERROR, "串口设备 [%s] 未打开", portname.c_str());
	}

	cfmakeraw(&myios);
	memset(&myios,0,sizeof(myios));

	cfsetispeed(&myios, speed);
	cfsetospeed(&myios, speed);

	myios.c_cflag |=CLOCAL;   /**Ignore serial port control line**/
	myios.c_cflag |=CREAD;    /**Set receive flag**/
	myios.c_cflag &=~CRTSCTS; /**Do not use flow control**/
	myios.c_cflag &= ~CSIZE;; /**Shield other data bits**/
	myios.c_cflag |=CS8;      /**Set 8 data bits**/
	myios.c_cflag &=~PARENB;  /**Set no parity bit**/
	myios.c_cflag &=~CSTOPB;  /**Set 1 stop bit**/
	myios.c_oflag &=~OPOST;   /**No processing, raw data output**/

	myios.c_cc[VTIME]=0;
	myios.c_cc[VMIN]=1;

	tcflush(fd,TCIOFLUSH);
	if(tcsetattr(fd,TCSANOW,&myios) < 0){
		log_message(ERROR, "tcsetattr : %s", strerror(errno));
		return false;
	}
	return true;
}

bool Serial::writeData(const void *data, int len)
{
	int ret = write(fd, data, len);
	if(ret < len){
		log_message(ERROR, "write revalue = [%d]: %s", ret, strerror(errno));
		return false;
	}

	return true;
}
//int Serial::readData(void *buf, int len, int sec, int msec)
//{
//    int ret, retval;
//    fd_set rfds;
//    struct timeval tv;

//    FD_ZERO(&rfds);
//    FD_SET(fd, &rfds);

//    tv.tv_sec=sec;
//    tv.tv_usec=msec * 1000;

//    retval = select(fd+1, &rfds, NULL, NULL, &tv);
//      if(retval > 0){
//          if(FD_ISSET(fd, &rfds)){
//              ret = read(fd, buf, len);
//              return ret;
//          }
//      }else if(retval < 0){
//          log_message(ERROR, "select : %s", strerror(errno));
//          return -1;
//      }
//    return 0;
//}

// 在规定时间内一直读数据然后将这段时间内读到的数据一起返回
int Serial::readData(void *buf, int bufSize, int sec, int msec) {
    char *buffer = static_cast<char *>(buf);
    int totalBytesRead = 0;
    int ret, retval;
    fd_set rfds;
    struct timeval tv;

    // 设置超时时间
    tv.tv_sec = sec;
    tv.tv_usec = msec * 1000;

    // 获取当前时间
    struct timeval startTime, currentTime;
    gettimeofday(&startTime, NULL);

    while (true) {
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);

        // 计算已用时间
        gettimeofday(&currentTime, NULL);
        long elapsedTime = (currentTime.tv_sec - startTime.tv_sec) * 1000000 +
                           (currentTime.tv_usec - startTime.tv_usec);

        // 检查是否超时
        if (elapsedTime >= (tv.tv_sec * 1000000 + tv.tv_usec)) {
            break; // 超时，退出读取
        }

        // 剩余的时间计算
        struct timeval remainingTime;
        remainingTime.tv_sec = (tv.tv_sec * 1000000 + tv.tv_usec - elapsedTime) / 1000000;
        remainingTime.tv_usec = (tv.tv_sec * 1000000 + tv.tv_usec - elapsedTime) % 1000000;

        retval = select(fd + 1, &rfds, NULL, NULL, &remainingTime);
        if (retval > 0) {
            if (FD_ISSET(fd, &rfds)) {
                // 尝试读取数据
                ret = read(fd, buffer + totalBytesRead, bufSize - totalBytesRead);
                if (ret < 0) {
                    log_message(ERROR, "读取数据时出错: %s", strerror(errno));
                    return -1; // 读取错误
                } else if (ret == 0) {
                    // 读取结束
                    break;
                }
                totalBytesRead += ret;

                // 检查缓冲区是否已满
                if (totalBytesRead >= bufSize) {
                    break; // 达到最大读取大小，退出
                }
            }
        } else if (retval < 0) {
            log_message(ERROR, "select 出错: %s", strerror(errno));
            return -1; // select 错误
        } else {
            break; // select 超时
        }
    }

    return totalBytesRead; // 返回实际读取的字节数
}



void Serial::closeSerial(void)
{
	close(fd);
	fd = -1;
}
