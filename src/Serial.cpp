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
	if (fd < 0)
	{
		log_message(ERROR, "Open %s: %s", path, strerror(errno));
		return false;
	}
	portname = path;
	return true;
}
bool Serial::setSerial(speed_t speed)
{
	if (fd < 0)
	{
		log_message(ERROR, "串口设备 [%s] 未打开", portname.c_str());
	}

	cfmakeraw(&myios);
	memset(&myios, 0, sizeof(myios));

	cfsetispeed(&myios, speed);
	cfsetospeed(&myios, speed);

	myios.c_cflag |= CLOCAL;   /**Ignore serial port control line**/
	myios.c_cflag |= CREAD;	   /**Set receive flag**/
	myios.c_cflag &= ~CRTSCTS; /**Do not use flow control**/
	myios.c_cflag &= ~CSIZE;
	;						  /**Shield other data bits**/
	myios.c_cflag |= CS8;	  /**Set 8 data bits**/
	myios.c_cflag &= ~PARENB; /**Set no parity bit**/
	myios.c_cflag &= ~CSTOPB; /**Set 1 stop bit**/
	myios.c_oflag &= ~OPOST;  /**No processing, raw data output**/

	myios.c_cc[VTIME] = 0;
	myios.c_cc[VMIN] = 1;

	tcflush(fd, TCIOFLUSH);
	if (tcsetattr(fd, TCSANOW, &myios) < 0)
	{
		log_message(ERROR, "tcsetattr : %s", strerror(errno));
		return false;
	}
	return true;
}

bool Serial::writeData(const void *data, int len)
{
	int ret = write(fd, data, len);
	if (ret < len)
	{
		//log_message(ERROR, "write revalue = [%d]: %s", ret, strerror(errno));
		return false;
	}

	return true;
}
int Serial::readData(void *buf, int len, int sec, int msec)
{
	int ret, retval;
	fd_set rfds;
	struct timeval tv;

	FD_ZERO(&rfds);
	FD_SET(fd, &rfds);

	tv.tv_sec = sec;
	tv.tv_usec = msec * 1000;

	retval = select(fd + 1, &rfds, NULL, NULL, &tv);
	if (retval > 0)
	{
		if (FD_ISSET(fd, &rfds))
		{
			ret = read(fd, buf, len);
			return ret;
		}
	}
	else if (retval < 0)
	{
		log_message(ERROR, "select : %s", strerror(errno));
		return -1;
	}

	return 0;
}
void Serial::closeSerial(void)
{
	close(fd);
	fd = -1;
}
