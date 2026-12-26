#ifndef NETWORK__Wire_H__
#define NETWORK__Wire_H__
#include <string>

/** The few things System Link needs from sockets, over lwIP on the console and the system's own on a PC. Nothing here waits. */
namespace Wire {
	enum State { OFF, STARTING, READY, NO_CABLE };
	/// Switches the network on. On the console that takes a few seconds, on its own thread
	void start();
	State state();

	/// A socket that takes callers, -1 if there is none to be had
	int listen(int port);
	/// The next caller, or -1
	int accept(int from);
	int call(unsigned address, int port);
	/// 1 through, 0 still ringing, -1 nobody there
	int through(int s);
	/// How much went out or came in, -1 when the other side is gone
	int send(int s, const char* data, int n);
	int receive(int s, char* data, int n);
	void close(int s);

	/// For shouting across the network and hearing it; port 0 when it only shouts
	int horn(int port);
	void shout(int s, int port, const char* data, int n);
	int hear(int s, char* data, int n, unsigned& address);
	unsigned addressOf(const char* text);
	std::string textOf(unsigned address);
}
#endif
