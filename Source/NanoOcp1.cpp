/* Copyright (c) 2022-2023, Christian Ahrens
 *
 * This file is part of NanoOcp <https://github.com/ChristianAhrens/NanoOcp>
 *
 * This library is free software; you can redistribute it and/or modify it under
 * the terms of the GNU Lesser General Public License version 3.0 as published
 * by the Free Software Foundation.
 *
 * This library is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public License for more
 * details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this library; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#include "NanoOcp1.h"

#include <cassert>


namespace NanoOcp1
{


//==============================================================================
NanoOcp1Base::NanoOcp1Base(const std::string& address, const int port)
{
    setAddress(address);
    setPort(port);
}

NanoOcp1Base::~NanoOcp1Base()
{
}

void NanoOcp1Base::setAddress(const std::string& address)
{
    m_address = address;
}

const std::string& NanoOcp1Base::getAddress() const
{
    return m_address;
}

void NanoOcp1Base::setPort(const int port)
{
    m_port = port;
}

int NanoOcp1Base::getPort() const
{
    return m_port;
}

bool NanoOcp1Base::processReceivedData(const ByteVector& data)
{
    if (onDataReceived)
        return onDataReceived(data);

    return false;
}

//==============================================================================
NanoOcp1Client::NanoOcp1Client(std::shared_ptr<NanoTimerScheduler> scheduler,
                               bool callbacksOnMessageThread,
                               ThreadPriority threadPriority)
    : NanoOcp1Client(std::move(scheduler), std::string{}, 0, callbacksOnMessageThread, threadPriority)
{
}

NanoOcp1Client::NanoOcp1Client(std::shared_ptr<NanoTimerScheduler> scheduler,
                               const std::string& address, int port,
                               bool callbacksOnMessageThread,
                               ThreadPriority threadPriority)
    : NanoOcp1Base(address, port),
      Ocp1Connection(scheduler, callbacksOnMessageThread, threadPriority),
      NanoTimer(std::move(scheduler))
{
}

NanoOcp1Client::~NanoOcp1Client()
{
    m_running = false;
    stopTimer();

    // See comment in Ocp1Connection destructor.
    disconnect(4000, Notify::no);
}

bool NanoOcp1Client::start()
{
    m_running = true;

    if (connectToSocket(getAddress(), getPort(), 50))
        return true; // connection immediately established
    else
        startTimer(500); // start trying to establish connection

    return false;
}

bool NanoOcp1Client::stop()
{
    m_running = false;

    stopTimer();

    disconnect(1000);

    if (onConnectionLost && !isConnected())
        onConnectionLost();

    return !isConnected();
}

bool NanoOcp1Client::isRunning()
{
    return m_running;
}

bool NanoOcp1Client::sendData(const ByteVector& data)
{
    if (!isConnected())
        return false;

    return Ocp1Connection::sendMessage(data);
}

void NanoOcp1Client::connectionMade()
{
    stopTimer();

    if (onConnectionEstablished)
        onConnectionEstablished();
}

void NanoOcp1Client::connectionLost()
{
    // Contained here, not just by dispatchOrCall's outer SafeInvoke: a throw must not skip the
    // timer restart below, or this client would silently stop retrying to reconnect.
    if (onConnectionLost)
        SafeInvoke(onConnectionLost);

    if (m_running)
        startTimer(500); // start trying to reestablish connection
}

void NanoOcp1Client::messageReceived(const ByteVector& message)
{
    processReceivedData(message);
}

void NanoOcp1Client::timerCallback()
{
    // If already connected, short-circuit so connectToSocket is not called. The live connection is safe.
    // If not connected, tries to connect. On success stopTimer() runs. On failure the timer keeps retrying.
    if (!isConnected() && connectToSocket(getAddress(), getPort(), 50))
        stopTimer();
}

//==============================================================================
NanoOcp1Server::NanoOcp1Server(std::shared_ptr<NanoTimerScheduler> scheduler,
                               bool callbacksOnMessageThread,
                               ThreadPriority threadPriority)
    : NanoOcp1Server(std::move(scheduler), std::string{}, 0, callbacksOnMessageThread, threadPriority)
{
}

NanoOcp1Server::NanoOcp1Server(std::shared_ptr<NanoTimerScheduler> scheduler,
                               const std::string& address, int port,
                               bool callbacksOnMessageThread,
                               ThreadPriority threadPriority)
    : NanoOcp1Base(address, port),
      Ocp1ConnectionServer(threadPriority),
      m_scheduler(std::move(scheduler)),
      m_callbacksOnMessageThread(callbacksOnMessageThread),
      m_threadPriority(threadPriority)
{
    // Stored now, dereferenced only when a client later connects; assert here to fail at the injection point.
    assert(m_scheduler && "NanoOcp1Server requires a non-null scheduler");
}

NanoOcp1Server::~NanoOcp1Server()
{
    stop();
}

bool NanoOcp1Server::start()
{
    return beginWaitingForSocket(getPort(), getAddress());
}

bool NanoOcp1Server::stop()
{
    if (m_activeConnection)
    {
        m_activeConnection->disconnect(1000);
        return !m_activeConnection->isConnected();
    }
    else
        return true;
}

bool NanoOcp1Server::sendData(const ByteVector& data)
{
    if (!m_activeConnection)
        return false;

    return m_activeConnection->sendData(data);
}

Ocp1Connection* NanoOcp1Server::createConnectionObject()
{
    m_activeConnection = std::make_unique<NanoOcp1Client>(
        m_scheduler, m_callbacksOnMessageThread, m_threadPriority);
    m_activeConnection->onDataReceived = this->onDataReceived;

    return m_activeConnection.get();
}


} // namespace NanoOcp1
