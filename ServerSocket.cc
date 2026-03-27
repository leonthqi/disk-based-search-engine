/*
 * Copyright ©2025 Chris Thachuk & Naomi Alterman.  All rights reserved.
 * Permission is hereby granted to students registered for University of
 * Washington CSE 333 for use solely during Autumn Quarter 2025 for
 * purposes of the course.  No other use, copying, distribution, or
 * modification is permitted without prior written consent. Copyrights
 * for third-party components of this work must be honored.  Instructors
 * interested in reusing these course materials should contact the
 * author.
 */

#include <stdio.h>       // for snprintf()
#include <unistd.h>      // for close(), fcntl()
#include <sys/types.h>   // for socket(), getaddrinfo(), etc.
#include <sys/socket.h>  // for socket(), getaddrinfo(), etc.
#include <arpa/inet.h>   // for inet_ntop()
#include <netdb.h>       // for getaddrinfo()
#include <errno.h>       // for errno, used by strerror()
#include <string.h>      // for memset, strerror()
#include <iostream>      // for std::cerr, etc.

#include "./ServerSocket.h"

extern "C" {
  #include "libhw1/CSE333.h"
}

using std::string;

namespace hw4 {

ServerSocket::ServerSocket(uint16_t port) {
  port_ = port;
  listen_sock_fd_ = -1;
}

ServerSocket::~ServerSocket() {
  // Close the listening socket if it's not zero.  The rest of this
  // class will make sure to zero out the socket if it is closed
  // elsewhere.
  if (listen_sock_fd_ != -1)
    close(listen_sock_fd_);
  listen_sock_fd_ = -1;
}

bool ServerSocket::BindAndListen(int ai_family, int *const listen_fd) {
  // Use "getaddrinfo," "socket," "bind," and "listen" to
  // create a listening socket on port port_.  Return the
  // listening socket through the output parameter "listen_fd"
  // and set the ServerSocket data member "listen_sock_fd_"

  // STEP 1:
  //
  struct addrinfo hints;
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = ai_family;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE;
  hints.ai_protocol = IPPROTO_TCP;
  
  string port_str = std::to_string(port_);
  
  struct addrinfo *res;
  int ret = getaddrinfo(nullptr, port_str.c_str(), &hints, &res);
  if (ret != 0) {
    return false;
  }
  
  int sock_fd = -1;
  for (struct addrinfo *rp = res; rp != nullptr; rp = rp->ai_next) {
    sock_fd = socket(rp->ai_family, 
                     rp->ai_socktype, 
                     rp->ai_protocol);
    if (sock_fd == -1) {
      continue;
    }
    
    int optval = 1;
    setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, 
               &optval, sizeof(optval));
    
    if (bind(sock_fd, rp->ai_addr, rp->ai_addrlen) == 0) {
      sock_family_ = rp->ai_family;
      break;
    }
    
    close(sock_fd);
    sock_fd = -1;
  }
  
  freeaddrinfo(res);
  
  if (sock_fd == -1) {
    return false;
  }
  
  if (listen(sock_fd, SOMAXCONN) != 0) {
    close(sock_fd);
    return false;
  }
  
  listen_sock_fd_ = sock_fd;
  *listen_fd = sock_fd;
  
  return true;
}

bool ServerSocket::Accept(int *const accepted_fd,
                          string *const client_addr,
                          uint16_t *const client_port,
                          string *const client_dns_name,
                          string *const server_addr,
                          string *const server_dns_name) const {
  // STEP 2:
  if (listen_sock_fd_ == -1) {
    return false;
  }
  
  // Accept a connection on the listening socket
  struct sockaddr_storage caddr;
  socklen_t caddr_len = sizeof(caddr);
  
  int client_fd = accept(listen_sock_fd_, 
                         reinterpret_cast<struct sockaddr*>(&caddr),
                         &caddr_len);
  
  if (client_fd < 0) {
    return false;
  }
  
  *accepted_fd = client_fd;
  
  char hostname[NI_MAXHOST];
  char portstr[NI_MAXSERV];
  
  if (getnameinfo(reinterpret_cast<struct sockaddr*>(&caddr),
                  caddr_len,
                  hostname, NI_MAXHOST,
                  portstr, NI_MAXSERV,
                  0) == 0) {
    *client_dns_name = string(hostname);
  } else {
    *client_dns_name = "[invalid]";
  }
  
  if (getnameinfo(reinterpret_cast<struct sockaddr*>(&caddr),
                  caddr_len,
                  hostname, NI_MAXHOST,
                  portstr, NI_MAXSERV,
                  NI_NUMERICHOST | NI_NUMERICSERV) == 0) {
    *client_addr = string(hostname);
    *client_port = static_cast<uint16_t>(std::stoi(portstr));
  } else {
    *client_addr = "[invalid]";
    *client_port = 0;
  }
  
  struct sockaddr_storage saddr;
  socklen_t saddr_len = sizeof(saddr);
  
  if (getsockname(client_fd,
                  reinterpret_cast<struct sockaddr*>(&saddr),
                  &saddr_len) < 0) {
    close(client_fd);
    return false;
  }

  if (getnameinfo(reinterpret_cast<struct sockaddr*>(&saddr),
                  saddr_len,
                  hostname, NI_MAXHOST,
                  portstr, NI_MAXSERV,
                  0) == 0) {
    *server_dns_name = string(hostname);
  } else {
    *server_dns_name = "[invalid]";
  }

  if (getnameinfo(reinterpret_cast<struct sockaddr*>(&saddr),
                  saddr_len,
                  hostname, NI_MAXHOST,
                  portstr, NI_MAXSERV,
                  NI_NUMERICHOST) == 0) {
    *server_addr = string(hostname);
  } else {
    *server_addr = "[invalid]";
  }
  
  return true;
}

}  // namespace hw4
