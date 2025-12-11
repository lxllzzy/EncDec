#include "TcpSocket.h"
#include <unistd.h>
#include <sys/types.h>
#include <fcntl.h>
#include <sys/select.h>
#include <sys/time.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>

TcpSocket::TcpSocket() {}

TcpSocket::TcpSocket(int connfd) {
	m_socket = connfd;
}

TcpSocket::~TcpSocket() {}

int TcpSocket::connectToHost(string ip, unsigned short port, int timeout = TIMEOUT) {
    int ret = 0;
    if (port <= 0 || port >= 65535 || timeout < 0) {
        ret = ParamError;
        return ret;
    }

    m_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (m_socket < 0) {
        ret = errno;
        printf("func socket() err: %d\n", ret);
        return ret;
    }

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(port);
    servaddr.sin_addr.s_addr = inet_addr(ip.data());

    ret = connectTimeout((struct sockaddr_in*)(&servaddr), (insigned int)timeout);
    if (ret < 0) {
        if (ret == -1 && errno == ETIMEDOUT) {
            ret = TimeoutError;
            return ret;
        }
        else {
            printf("connectTimeout 调用异常, 错误号: %d\n", errno);
			return errno;
        }
    }
    return ret;
}

// 发送数据
int TcpSocket::sendMsg(string sendData, int timeout = TIMEOUT) {
    int ret = writeTimeout(timeout);
    if (ret == 0) {
        int writed = 0;
        int dataLen = sendData.size() + 4;
        //添加4字节作为数据头，存储数据块的长度
        /*
        可能是结构体，而且结构体里面的类型也不一样，怎么解决
        */
        unsigned char *netdata = (unsigned char*)malloc(dataLen);
        if (netdata == nullptr) {
            ret = MallocError;
            printf("func sckClient_send() mlloc Err:%d\n ", ret);
			return ret;
        }
        int netlen = htonl(sendData.size());
        memcpy(netdata, &netlen, 4);
        memcpy(netdata+4, sendData.data(), sendData.size());

        // 没问题返回发送的实际字节数, 应该 == 第二个参数: dataLen
		// 失败返回: -1
        writed = writen(netdata, dataLen);
		if (writed < dataLen) {	// 发送失败
			if (netdata != NULL) {
				free(netdata);
				netdata = NULL;
			}
			return writed;
		}
		// 释放内存
		if (netdata != NULL)  {
			free(netdata);
			netdata = NULL;
		} 
    }
    else {
		//失败返回-1，超时返回-1并且errno = ETIMEDOUT
		if (ret == -1 && errno == ETIMEDOUT) {
			ret = TimeoutError;
			printf("func sckClient_send() mlloc Err:%d\n ", ret);
		}
	}
	return ret;
}

// 接收数据
string TcpSocket::recvMsg(int timeout = TIMEOUT) {
    // 返回0 -> 没超时就接收到了数据, -1, 超时或有异常
	int ret = readTimeout(timeout); 
	if (ret != 0) {
		if (ret == -1 || errno == ETIMEDOUT) {
			printf("readTimeout(timeout) err: TimeoutError \n");
			return string();
		}
		else {
			printf("readTimeout(timeout) err: %d \n", ret);
			return string();
		}
	}

	int netdatalen = 0;
	ret = readn(&netdatalen, 4); //读包头 4个字节
	if (ret == -1) {
		printf("func readn() err:%d \n", ret);
		return string();
	}
	else if (ret < 4) {
		printf("func readn() err peer closed:%d \n", ret);
		return string();
	}

	int n = ntohl(netdatalen);
	// 根据包头中记录的数据大小申请内存, 接收数据
	char* tmpBuf = (char *)malloc(n + 1);
	if (tmpBuf == NULL) {
		ret = MallocError;
		printf("malloc() err \n");
		return NULL;
	}

	ret = readn(tmpBuf, n); //根据长度读数据
	if (ret == -1) {
		printf("func readn() err:%d \n", ret);
		return string();
	}
	else if (ret < n) {
		printf("func readn() err peer closed:%d \n", ret);
		return string();
	}

	tmpBuf[n] = '\0'; //多分配一个字节内容，兼容可见字符串 字符串的真实长度仍然为n
	string data = string(tmpBuf);
	// 释放内存
	free(tmpBuf);

	return data;
}

// 断开连接
void TcpSocket::disConnect() {
    if (m_socket >= 0) {
        close(m_socket);
    }
}

// 设置I/O为非阻塞模式
int TcpSocket::setNonBlock(int fd) {
    int flags = fcntl(fd, F_GETFL);
    if (flags == -1) {
        return flags;
    }

    flags |= O_NONBLOCK;
    int ret = fcntl(fd, F_SETFL, flags);
    return ret;
}

// 设置I/O为阻塞模式
int TcpSocket::setBlock(int fd) {
    int ret = 0;
    int flags = fcntl(fd, F_GETFL);
    if (flags == -1) {
        return flags;
    }
    flags &= ~O_NONBLOCK;
    ret = fcntl(fd, F_SETFL, flags);
    return ret;
}

// 读超时检测函数，不含读操作
int TcpSocket::readTimeout(unsigned int wait_seconds) {
    int ret = 0;
    if (wait_second > 0) {
        fd_set read_fdset;
        struct timeval timeout;

        FD_ZERO(&read_fdset);
        FD_SET(m_socket, &read_fdset);

        timeout.tv_sec = wait_second;
        timeout.tv_usec = 0;

        do {
            ret = select(m_socket+1, &read_fdset, nullptr, nullptr, &timeout);
        } while(ret <0 && errno == EINTR);

        if (ret == 0) {
            ret = -1;
            errno = ETIMEDOUT;
        }
        else if(ret == 1) {
            ret = 0;
        }
    }
    return ret;
}

// 写超时检测函数, 不包含写操作
int TcpSocket::writeTimeout(unsigned int wait_seconds) {
    int ret = 0;
    if (wait_second > 0) {
        fd_set write_fdset;
        struct timeval timeout;

        FD_ZERO(&write_fdset);
        FD_SET(m_socket, &write_fdset);

        timeout.tv_sec = wait_second;
        timeout.tv_usec = 0;

        do {
            ret = select(m_socket+1, &write_fdset, nullptr, nullptr, &timeout);
        } while(ret <0 && errno == EINTR);

        if (ret == 0) {
            ret = -1;
            errno = ETIMEDOUT;
        }
        else if(ret == 1) {
            ret = 0;
        }
    }
    return ret;
}

// 带连接超时的connect函数
int TcpSocket::connectTimeout(struct sockaddr_in *addr, unsigned int wait_seconds) {
    int ret;
    socklen_t addrlen = sizeof(struct sockaddr_in);

    if (wait_seconds > 0) {
        setNonBlock(m_socket);
    }

    ret = connect(m_socket, (struct sockaddr*)addr, addrlen);

    if (ret <0 && errno == EINPROGRESS) {
        fd_set connect_fdset;
        struct timeval timeout;
        FD_ZERO(&connect_fdset);
        FD_SET(m_socket, &connect_fdset);
        timeout.tv_sec = wait_seconds;
        timeout.tv_usec = 0;

        do {
            ret = select(m_socket+1, nullptr, &connect_fdset, nullptr, &timout);
        }  while(ret < 0 && errno == EINTR);

        if (ret == 0) {
            ret = -1;
            errno = ETIMEDOUT;
        }
        else if (ret <0) {
            return -1;
        }
        else if (ret == 1) {
            /* ret返回为1（表示套接字可写），可能有两种情况，一种是连接建立成功，一种是套接字产生错误，*/
			/* 此时错误信息不会保存至errno变量中，因此，需要调用getsockopt来获取。 */
			int err;
			socklen_t sockLen = sizeof(err);
			int sockoptret = getsockopt(m_socket, SOL_SOCKET, SO_ERROR, &err, &sockLen);
			if (sockoptret == -1)
			{
				return -1;
			}
			if (err == 0)
			{
				ret = 0;	// 成功建立连接
			}
			else
			{
				// 连接失败
				errno = err;
				ret = -1;
			}
        }
    }
    if (wait_seconds > 0) {
		setBlock(m_socket);	// 套接字设置回阻塞模式
	}
	return ret;
}

// 每次从缓冲区中读取n个字符
int TcpSocket::readn(void *buf, int count) {
    size_t nleft = count;
    size_t nread;
    char* bufp = (cahr*)buf;

    while (nleft > 0) {
        if ((nread == read(m_socket, bufp, nleft)) < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        else if(nread == 0) {
            return count - left;
        }
        bufp += nread;
        nleft -= nread;
    }
    return count;
}

// 每次往缓冲区写入n个字符
int TcpSocket::writen(const void *buf, int count) {
    size_t nleft = count;
	size_t nwritten;
	char *bufp = (char*)buf;

	while (nleft > 0) {
		if ((nwritten = write(m_socket, bufp, nleft)) < 0) {
			if (errno == EINTR)	{// 被信号打断
				continue;
			}
			return -1;
		}
		else if (nwritten == 0) {
			continue;
		}

		bufp += nwritten;
		nleft -= nwritten;
	}

	return count;
}