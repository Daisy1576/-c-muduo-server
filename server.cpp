
#include <iostream>
#include <muduo/net/TcpServer.h> 
#include <muduo/net/EventLoop.h>
#include <muduo/net/InetAddress.h>
#include <functional>
#include <string>
using namespace std;
using namespace muduo;
using namespace muduo::net;
using namespace placeholders;

/*
基于muduo网络库开发服务器程序
1.组合TcpServer对象
2.创建Eventloop事件循环对象
3.明确TcpServer构造函数需要什么的参数，输出chatserver的构造函数
4.在当前服务器类的构造函数当中，注册处理连接的回调函数和读写事件的回调函数
5.设置合适的服务端线程数量，Moduo会自己划分work，监听
*/

class ChatServer {
public:
	ChatServer(EventLoop* loop,   //事件循环
		const InetAddress& listenAddr,  //ip+_端口
		const string& nameArg)
		: _server(loop, listenAddr, nameArg), _loop(loop)
	{
		//给服务器注册用户连接的创建和断开回调
		_server.setConnectionCallback(std::bind(&ChatServer::onConnection
			, this, _1));

		//给服务器注册用户读写事件回调
		_server.setMessageCallback(std::bind(&ChatServer::onMessage, this, _1, _2, _3
		));

		//设置服务器端的线程数量  1个io线程，3gework线程
		_server.setThreadNum(4);

		//开启事件循环

	}
	void start()
	{
		_server.start();
	}
private:
	//专门处理用户的连接创建与断开  epoll
	void onConnection(const TcpConnectionPtr& conn)
	{
		if (conn->connected())
		{
			cout << conn->peerAddress().toIpPort() << "->" <<
				conn->localAddress().toIpPort() << "stat:online" << endl;
		}
		else
		{
			cout << conn->peerAddress().toIpPort() << "->" <<
			conn->localAddress().toIpPort() << "stat:offline" << endl;
			conn->shutdown();  //close(fd)
		
		}
	}

	//处理用户读写数据
	void onMessage(const TcpConnectionPtr& conn,   //连接
		Buffer* buffer,   //缓冲区
		Timestamp time)  //接收到数据的时间信息
	{
		string buf = buffer->retrieveAllAsString();
		cout << "recv date:" << buf << "time:" << time.toString() << endl;
		conn->send(buf);
	}

	TcpServer _server; //1
	EventLoop* _loop;  //2
};


int main()
{
	EventLoop loop;
	InetAddress addr("192.168.137.129", 6000);
	ChatServer server(&loop, addr, "chatServer");

	server.start(); //启动


	loop.loop();  //epoll_wait以阻塞的方式等待新用户连接，已连接用户读写事件
	return 0;
}

