/*************************************************************************
    > File Name: Serial.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-09-26
 ************************************************************************/

#ifndef _SERIAL_H_
#define _SERIAL_H_

#include <termios.h>
#include <string>
#include <QThread>

class Serial : public QThread {
    Q_OBJECT
	public:
		Serial();
		~Serial();

		bool openSerial(const char *path);
		bool setSerial(speed_t speed);
		bool writeData(const void *data, int len);
		int readData(void *buf, int len, int sec, int msec);
		void closeSerial(void);
	private:
		int fd;
		std::string portname;
		struct termios  myios;
};


#endif //_SERIAL_H_
