#include "stdafx.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

#include "WorldMonitor.h"
#include "RuntimePaths.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <cstdint>
#include <deque>
#include <fstream>
#include <iomanip>
#include <locale>
#include <mutex>
#include <sstream>
#include <thread>
#include <utility>

namespace game
{
namespace
{
using Clock = std::chrono::steady_clock;

std::string Quote(const std::string &value)
{
    std::ostringstream out;
    out << '"';
    for (unsigned char ch : value)
    {
        switch (ch)
        {
        case '"':
            out << "\\\"";
            break;
        case '\\':
            out << "\\\\";
            break;
        case '\b':
            out << "\\b";
            break;
        case '\f':
            out << "\\f";
            break;
        case '\n':
            out << "\\n";
            break;
        case '\r':
            out << "\\r";
            break;
        case '\t':
            out << "\\t";
            break;
        default:
            if (ch < 0x20)
            {
                out << "\\u00" << std::hex << std::setw(2) << std::setfill('0')
                    << static_cast<unsigned int>(ch) << std::dec;
            }
            else
            {
                out << static_cast<char>(ch);
            }
        }
    }
    out << '"';
    return out.str();
}

std::string Timestamp()
{
    SYSTEMTIME time;
    GetSystemTime(&time);
    char value[64];
    sprintf_s(value,
              "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ",
              time.wYear,
              time.wMonth,
              time.wDay,
              time.wHour,
              time.wMinute,
              time.wSecond,
              time.wMilliseconds);
    return value;
}

std::string JsonNumber(float value)
{
    if (!std::isfinite(value))
    {
        return "null";
    }
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(3) << value;
    return out.str();
}

const char *EventName(WorldEventType type)
{
    switch (type)
    {
    case WorldEventType::MonsterDefeated:
        return "monster_defeated";
    case WorldEventType::MonsterRespawned:
        return "monster_respawned";
    case WorldEventType::Murder:
        return "murder";
    case WorldEventType::Rumor:
        return "rumor";
    case WorldEventType::QuestAccepted:
        return "quest_accepted";
    case WorldEventType::QuestProgress:
        return "quest_progress";
    case WorldEventType::QuestCompleted:
        return "quest_completed";
    case WorldEventType::Choice:
        return "choice";
    case WorldEventType::Travel:
        return "travel";
    case WorldEventType::PlayerRescued:
        return "player_rescued";
    case WorldEventType::Relationship:
        return "relationship";
    case WorldEventType::LifeDay:
        return "life_day";
    case WorldEventType::NaturalDeath:
        return "natural_death";
    case WorldEventType::Succession:
        return "succession";
    case WorldEventType::StayResult:
        return "stay_result";
    case WorldEventType::CharacterTransition:
        return "character_transition";
    default:
        return "system";
    }
}

std::string EmbeddedAsset(const wchar_t *name)
{
    HRSRC resource = FindResourceW(nullptr, name, MAKEINTRESOURCEW(10));
    if (!resource)
    {
        return {};
    }
    HGLOBAL loaded = LoadResource(nullptr, resource);
    const char *bytes = static_cast<const char *>(LockResource(loaded));
    const DWORD size = SizeofResource(nullptr, resource);
    return bytes ? std::string(bytes, size) : std::string{};
}

std::string Lower(std::string value)
{
    for (char &ch : value)
    {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return value;
}

std::string Header(const std::string &request, const std::string &name)
{
    std::istringstream lines(request);
    std::string line;
    std::getline(lines, line);
    while (std::getline(lines, line))
    {
        const auto colon = line.find(':');
        if (colon == std::string::npos || Lower(line.substr(0, colon)) != name)
        {
            continue;
        }
        const auto start = line.find_first_not_of(" \t", colon + 1);
        if (start == std::string::npos)
        {
            return {};
        }
        const auto end = line.find_last_not_of(" \t\r");
        return line.substr(start, end - start + 1);
    }
    return {};
}
} // namespace

struct WorldMonitor::Impl
{
    struct Event
    {
        unsigned long long id = 0;
        WorldEventType type = WorldEventType::System;
        int town = -1;
        double elapsed = 0;
        std::string json;
    };

    struct Totals
    {
        unsigned long long defeats = 0, murders = 0, rumors = 0;
    };

    Clock::time_point start = Clock::now(), lastFlush = start, lastStateLog = start;
    std::mutex mutex;
    std::atomic<bool> running{false};
    std::thread server;
    SOCKET listener = INVALID_SOCKET;
    bool winsock = false;
    unsigned short port = 8765;
    unsigned long long sequence = 0, eventSequence = 0, epoch = 1, droppedEvents = 0;
    std::string session = Timestamp() + "-" + std::to_string(GetCurrentProcessId());
    std::string state =
        R"({"schemaVersion":1,"type":"waiting","message":"게임 상태를 기다립니다."})";
    std::deque<Event> events;
    Totals totals[5];
    std::ofstream eventLog, stateLog;
    bool stateLogging = false, eventLogging = false;
    std::uint64_t stateBytes = 0, eventBytes = 0;
    std::string html, css, javascript;

    struct CommandEntry
    {
        MonitorCommand command;
        Clock::time_point accepted;
        std::string status = "queued", message;
    };

    std::deque<CommandEntry> commands;
    unsigned long long commandSequence = 0;

    std::string CommandJson(const CommandEntry &entry) const
    {
        return "{\"sessionId\":" + Quote(session) + ",\"id\":" + std::to_string(entry.command.id) +
               ",\"status\":" + Quote(entry.status) + ",\"message\":" + Quote(entry.message) +
               ",\"snapshotSequence\":" + std::to_string(sequence) + "}";
    }

    double Elapsed() const
    {
        return std::chrono::duration<double>(Clock::now() - start).count();
    }

    void WriteLog(std::ofstream &file,
                  bool &enabled,
                  std::uint64_t &bytes,
                  std::uint64_t limit,
                  const std::string &json)
    {
        if (!enabled)
        {
            return;
        }
        if (bytes + json.size() + 1 > limit)
        {
            enabled = false;
            file.flush();
            std::printf("[모니터링] 로그 크기 제한에 도달해 해당 파일 기록을 중단합니다.\n");
            return;
        }
        file << json << '\n';
        bytes += json.size() + 1;
        if (!file)
        {
            enabled = false;
            std::printf("[모니터링] 로그 파일 쓰기에 실패했습니다.\n");
        }
    }

    void Reply(SOCKET client,
               const std::string &status,
               const std::string &contentType,
               const std::string &body)
    {
        std::string response =
            "HTTP/1.1 " + status + "\r\nContent-Type: " + contentType +
            "\r\nContent-Length: " + std::to_string(body.size()) +
            "\r\nConnection: close\r\nCache-Control: no-store\r\n"
            "X-Content-Type-Options: nosniff\r\n"
            "Access-Control-Allow-Origin: null\r\n"
            "Content-Security-Policy: default-src 'none'; script-src 'self'; style-src 'self'; "
            "connect-src 'self' http://127.0.0.1:* http://localhost:*; base-uri 'none'; "
            "frame-ancestors 'none'\r\n\r\n" +
            body;
        std::size_t offset = 0;
        while (offset < response.size() && running)
        {
            const int count =
                send(client,
                     response.data() + offset,
                     static_cast<int>((std::min)(response.size() - offset, std::size_t(16384))),
                     0);
            if (count <= 0)
            {
                break;
            }
            offset += count;
        }
    }

    void Serve(SOCKET client)
    {
        DWORD timeout = 250;
        setsockopt(client,
                   SOL_SOCKET,
                   SO_RCVTIMEO,
                   reinterpret_cast<const char *>(&timeout),
                   sizeof(timeout));
        setsockopt(client,
                   SOL_SOCKET,
                   SO_SNDTIMEO,
                   reinterpret_cast<const char *>(&timeout),
                   sizeof(timeout));
        std::string request;
        char buffer[2048];
        const auto deadline = Clock::now() + std::chrono::milliseconds(750);
        while (running && Clock::now() < deadline && request.size() < 8192 &&
               request.find("\r\n\r\n") == std::string::npos)
        {
            const int count = recv(client, buffer, sizeof(buffer), 0);
            if (count <= 0)
            {
                break;
            }
            request.append(buffer, count);
        }
        if (request.size() >= 8192 || request.find("\r\n\r\n") == std::string::npos)
        {
            Reply(client, "400 Bad Request", "text/plain; charset=utf-8", "잘못된 요청입니다.");
            return;
        }

        std::istringstream firstLine(request.substr(0, request.find("\r\n")));
        std::string method, path, version;
        firstLine >> method >> path >> version;
        const std::string address = "127.0.0.1:" + std::to_string(port);
        const std::string localAddress = "localhost:" + std::to_string(port);
        const std::string host = Lower(Header(request, "host"));
        const std::string origin = Header(request, "origin");
        if ((host != address && host != localAddress) ||
            (!origin.empty() && origin != "null" && origin != "http://" + address &&
             origin != "http://" + localAddress))
        {
            Reply(client, "403 Forbidden", "text/plain; charset=utf-8", "로컬 요청만 지원합니다.");
            return;
        }
        if (version != "HTTP/1.1" && version != "HTTP/1.0")
        {
            Reply(client, "400 Bad Request", "text/plain", "Invalid HTTP version");
            return;
        }
        // Commands are available only to local non-browser clients. No CORS preflight
        // or Origin (including file:// null) is accepted on the command endpoints.
        if (path == "/api/commands" && method == "POST")
        {
            if (!origin.empty() || Header(request, "x-game-control") != "1" ||
                Header(request, "content-type") != "text/plain" ||
                !Header(request, "transfer-encoding").empty())
            {
                Reply(client, "403 Forbidden", "text/plain", "Local control client required");
                return;
            }
            const std::string lengthText = Header(request, "content-length");
            if (lengthText.empty() || lengthText.size() > 3 ||
                lengthText.find_first_not_of("0123456789") != std::string::npos)
            {
                Reply(client, "400 Bad Request", "text/plain", "Invalid Content-Length");
                return;
            }
            const auto length = static_cast<std::size_t>(std::stoul(lengthText));
            const auto bodyStart = request.find("\r\n\r\n") + 4;
            if (!length || length > 128)
            {
                Reply(client, "413 Payload Too Large", "text/plain", "Command limit: 128 bytes");
                return;
            }
            while (request.size() < bodyStart + length && running && Clock::now() < deadline)
            {
                const int count =
                    recv(client, buffer, static_cast<int>(bodyStart + length - request.size()), 0);
                if (count <= 0)
                {
                    break;
                }
                request.append(buffer, count);
            }
            if (request.size() != bodyStart + length)
            {
                Reply(client, "400 Bad Request", "text/plain", "Incomplete command body");
                return;
            }
            MonitorCommand command;
            std::istringstream body(request.substr(bodyStart, length));
            body.imbue(std::locale::classic());
            bool valid = static_cast<bool>(body >> command.kind >> command.name);
            if (command.kind == "move")
            {
                valid = valid && static_cast<bool>(body >> command.durationMs) &&
                        command.durationMs >= 1 && command.durationMs <= 2000 &&
                        (command.name == "up" || command.name == "down" || command.name == "left" ||
                         command.name == "right");
            }
            else if (command.kind == "action")
            {
                const std::string allowed = " interact journal relationships farm rest call "
                                            "next_character faster_time rain postfx start_supper_demo share_harvest demo_next_day leave_demo "
                                            "choice_1 choice_2 choice_3 choice_4 choice_5 "
                                            "choice_6 choice_7 cancel ";
                valid = valid && allowed.find(" " + command.name + " ") != std::string::npos;
            }
            else
            {
                valid = false;
            }
            std::string extra;
            if (!valid || (body >> extra))
            {
                Reply(client, "400 Bad Request", "text/plain", "Invalid command or arguments");
                return;
            }
            std::string receipt;
            {
                std::lock_guard<std::mutex> lock(mutex);
                std::size_t pending = 0;
                for (const auto &entry : commands)
                {
                    if (entry.status == "queued" || entry.status == "running")
                    {
                        ++pending;
                    }
                }
                if (pending >= 32)
                {
                    Reply(client, "429 Too Many Requests", "text/plain", "Command queue full");
                    return;
                }
                command.id = ++commandSequence;
                CommandEntry entry;
                entry.command = command;
                entry.accepted = Clock::now();
                commands.push_back(entry);
                // Keep all pending requests and the most recent terminal receipts.
                while (commands.size() > 160)
                {
                    auto old =
                        std::find_if(commands.begin(),
                                     commands.end(),
                                     [](const CommandEntry &item)
                                     {
                                         return item.status != "queued" && item.status != "running";
                                     });
                    if (old == commands.end())
                    {
                        break;
                    }
                    commands.erase(old);
                }
                receipt = CommandJson(commands.back());
            }
            Reply(client, "202 Accepted", "application/json; charset=utf-8", receipt);
            return;
        }
        if (method != "GET")
        {
            Reply(client,
                  "405 Method Not Allowed",
                  "text/plain; charset=utf-8",
                  "조회 요청만 지원합니다.");
            return;
        }

        path = path.substr(0, path.find('?'));
        if (path.compare(0, 14, "/api/commands/") == 0)
        {
            const std::string idText = path.substr(14);
            std::string receipt;
            {
                std::lock_guard<std::mutex> lock(mutex);
                for (auto &entry : commands)
                {
                    if (std::to_string(entry.command.id) != idText)
                    {
                        continue;
                    }
                    if ((entry.status == "queued" || entry.status == "running") &&
                        Clock::now() - entry.accepted > std::chrono::seconds(5))
                    {
                        entry.status = "expired";
                        entry.message = "Game loop did not finish within 5 seconds";
                    }
                    receipt = CommandJson(entry);
                    break;
                }
            }
            Reply(client,
                  receipt.empty() ? "404 Not Found" : "200 OK",
                  "application/json; charset=utf-8",
                  receipt.empty() ? "{}" : receipt);
        }
        else if (path == "/api/state")
        {
            std::string copy;
            {
                std::lock_guard<std::mutex> lock(mutex);
                copy = state;
            }
            Reply(client, "200 OK", "application/json; charset=utf-8", copy);
        }
        else if (path == "/" || path == "/index.html")
        {
            Reply(client, "200 OK", "text/html; charset=utf-8", html);
        }
        else if (path == "/dashboard.css")
        {
            Reply(client, "200 OK", "text/css; charset=utf-8", css);
        }
        else if (path == "/dashboard.js")
        {
            Reply(client, "200 OK", "text/javascript; charset=utf-8", javascript);
        }
        else
        {
            Reply(client, "404 Not Found", "text/plain; charset=utf-8", "찾을 수 없습니다.");
        }
    }

    void ServerLoop()
    {
        while (running)
        {
            fd_set sockets;
            FD_ZERO(&sockets);
            FD_SET(listener, &sockets);
            timeval timeout = {0, 100000};
            const int ready = select(0, &sockets, nullptr, nullptr, &timeout);
            if (ready == SOCKET_ERROR)
            {
                break;
            }
            if (ready <= 0)
            {
                continue;
            }
            SOCKET client = accept(listener, nullptr, nullptr);
            if (client == INVALID_SOCKET)
            {
                continue;
            }
            Serve(client);
            shutdown(client, SD_BOTH);
            closesocket(client);
        }
        closesocket(listener);
        listener = INVALID_SOCKET;
        running = false;
    }
};

WorldMonitor::WorldMonitor() : impl_(new Impl)
{
}

WorldMonitor::~WorldMonitor()
{
    Stop();
}

double WorldMonitor::ElapsedSeconds() const
{
    return impl_->Elapsed();
}

bool WorldMonitor::TakeCommand(MonitorCommand &command)
{
    std::lock_guard<std::mutex> lock(impl_->mutex);
    for (auto &entry : impl_->commands)
    {
        if (entry.status != "queued")
        {
            continue;
        }
        if (Clock::now() - entry.accepted > std::chrono::seconds(5))
        {
            entry.status = "expired";
            entry.message = "Game loop did not consume command within 5 seconds";
            continue;
        }
        entry.status = "running";
        command = entry.command;
        command.expiresAt = entry.accepted + std::chrono::seconds(5);
        return true;
    }
    return false;
}

void WorldMonitor::FinishCommand(unsigned long long id, bool success, const std::string &message)
{
    std::lock_guard<std::mutex> lock(impl_->mutex);
    for (auto &entry : impl_->commands)
    {
        if (entry.command.id == id && entry.status == "running")
        {
            entry.status = success ? "completed" : "rejected";
            entry.message = message;
            break;
        }
    }
}

bool WorldMonitor::Start(const std::wstring &baseDirectory, unsigned short port)
{
    auto &data = *impl_;
    if (data.server.joinable())
    {
        return data.running;
    }
    data.port = port;
    const std::wstring directory = baseDirectory + L"/world_monitor_logs";
    if (EnsureDirectory(directory))
    {
        const std::string stamp = Timestamp();
        std::wstring name(stamp.begin(), stamp.end());
        for (wchar_t &ch : name)
        {
            if (ch == L':' || ch == L'.')
            {
                ch = L'-';
            }
        }
        const auto prefix = directory + L"/" + name + L"_" + std::to_wstring(GetCurrentProcessId());
        data.eventLog.open((prefix + L"_events.jsonl").c_str());
        data.stateLog.open((prefix + L"_states.jsonl").c_str());
        data.stateLog.imbue(std::locale::classic());
        data.eventLogging = static_cast<bool>(data.eventLog);
        data.stateLogging = static_cast<bool>(data.stateLog);
        if (!data.eventLogging || !data.stateLogging)
        {
            std::printf("[모니터링] 일부 로그 파일을 열지 못했습니다.\n");
        }
        for (const auto &event : data.events)
        {
            data.WriteLog(
                data.eventLog, data.eventLogging, data.eventBytes, 64ull * 1024 * 1024, event.json);
        }
        std::printf("[모니터링] 기록 위치: %s\n", Utf8Path(directory).c_str());
    }
    else
    {
        std::printf("[모니터링] 기록 폴더를 만들 수 없습니다. 실시간 상태는 계속 제공됩니다.\n");
    }

    data.html = EmbeddedAsset(L"MONITOR_HTML");
    data.css = EmbeddedAsset(L"MONITOR_CSS");
    data.javascript = EmbeddedAsset(L"MONITOR_JS");
    if (data.html.empty() || data.css.empty() || data.javascript.empty())
    {
        std::printf("[모니터링] 대시보드 리소스가 누락되었습니다.\n");
        return false;
    }

    WSADATA sockets;
    const int startup = WSAStartup(MAKEWORD(2, 2), &sockets);
    if (startup)
    {
        std::printf("[모니터링] 네트워크 초기화 실패: %d\n", startup);
        return false;
    }
    data.winsock = true;
    data.listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    BOOL exclusive = TRUE;
    if (data.listener != INVALID_SOCKET)
    {
        setsockopt(data.listener,
                   SOL_SOCKET,
                   SO_EXCLUSIVEADDRUSE,
                   reinterpret_cast<const char *>(&exclusive),
                   sizeof(exclusive));
    }
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);
    if (data.listener == INVALID_SOCKET ||
        bind(data.listener, reinterpret_cast<const sockaddr *>(&address), sizeof(address)) ||
        listen(data.listener, 8))
    {
        const int error = WSAGetLastError();
        if (data.listener != INVALID_SOCKET)
        {
            closesocket(data.listener);
        }
        data.listener = INVALID_SOCKET;
        WSACleanup();
        data.winsock = false;
        std::printf(
            "[모니터링] 포트 %u 연결 실패: %d. GAME_MONITOR_PORT로 포트를 바꿀 수 있습니다.\n",
            static_cast<unsigned int>(port),
            error);
        return false;
    }

    data.running = true;
    try
    {
        data.server = std::thread(
            [&data]()
            {
                data.ServerLoop();
            });
    }
    catch (...)
    {
        data.running = false;
        closesocket(data.listener);
        data.listener = INVALID_SOCKET;
        WSACleanup();
        data.winsock = false;
        std::printf("[모니터링] 조회 서버 스레드를 생성하지 못했습니다.\n");
        return false;
    }
    std::printf("[모니터링] 브라우저 주소: http://127.0.0.1:%u/\n",
                static_cast<unsigned int>(port));
    Record(WorldEventType::System, -1, "로컬 세계 모니터링을 시작했습니다.");
    return true;
}

void WorldMonitor::Stop()
{
    if (!impl_)
    {
        return;
    }
    auto &data = *impl_;
    if (data.server.joinable())
    {
        Record(WorldEventType::System, -1, "로컬 세계 모니터링을 종료했습니다.");
    }
    data.running = false;
    if (data.server.joinable())
    {
        data.server.join();
    }
    if (data.winsock)
    {
        WSACleanup();
        data.winsock = false;
    }
    data.eventLog.close();
    data.stateLog.close();
}

void WorldMonitor::Record(WorldEventType type,
                          int townId,
                          const std::string &description,
                          const std::string &actorId,
                          const std::string &targetId)
{
    auto &data = *impl_;
    if (townId < -1 || townId >= 5)
    {
        return;
    }
    std::lock_guard<std::mutex> lock(data.mutex);
    Impl::Event event;
    event.id = ++data.eventSequence;
    event.type = type;
    event.town = townId;
    event.elapsed = data.Elapsed();
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(3) << "{\"id\":" << event.id
        << ",\"schemaVersion\":1,\"type\":\"event\",\"sessionId\":" << Quote(data.session)
        << ",\"epoch\":" << data.epoch << ",\"timestamp\":" << Quote(Timestamp())
        << ",\"elapsedSeconds\":" << event.elapsed << ",\"eventType\":" << Quote(EventName(type))
        << ",\"townId\":";
    if (townId < 0)
    {
        out << "null";
    }
    else
    {
        out << townId;
    }
    out << ",\"actorId\":" << Quote(actorId) << ",\"targetId\":" << Quote(targetId)
        << ",\"description\":" << Quote(description)
        << ",\"verification\":" << Quote(type == WorldEventType::Rumor ? "unverified" : "observed")
        << '}';
    event.json = out.str();
    data.events.push_back(event);
    if (data.events.size() > 500)
    {
        data.events.pop_front();
        ++data.droppedEvents;
    }
    if (townId >= 0)
    {
        if (type == WorldEventType::MonsterDefeated)
        {
            ++data.totals[townId].defeats;
        }
        if (type == WorldEventType::Murder)
        {
            ++data.totals[townId].murders;
        }
        if (type == WorldEventType::Rumor)
        {
            ++data.totals[townId].rumors;
        }
    }
    data.WriteLog(
        data.eventLog, data.eventLogging, data.eventBytes, 64ull * 1024 * 1024, event.json);
}

void WorldMonitor::ResetTracking(const std::string &reason)
{
    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        impl_->events.clear();
        impl_->droppedEvents = 0;
        for (auto &total : impl_->totals)
        {
            total = {};
        }
        ++impl_->epoch;
    }
    Record(WorldEventType::System, -1, reason);
}

void WorldMonitor::Publish(const MonitorSnapshot &snapshot)
{
    auto &data = *impl_;
    std::lock_guard<std::mutex> lock(data.mutex);
    const double elapsed = data.Elapsed();
    int loadedMonsters = 0;
    int presentNpcs = 0;
    for (const auto &npc : snapshot.npcs)
    {
        if (npc.actorPresent)
        {
            ++presentNpcs;
        }
    }
    for (const auto &monster : snapshot.monsters)
    {
        if (monster.health > 0 && monster.enabled)
        {
            ++loadedMonsters;
        }
    }
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::boolalpha << std::fixed << std::setprecision(3)
        << "{\"schemaVersion\":1,\"type\":\"snapshot\",\"sessionId\":" << Quote(data.session)
        << ",\"epoch\":" << data.epoch << ",\"sequence\":" << ++data.sequence
        << ",\"timestamp\":" << Quote(Timestamp()) << ",\"elapsedSeconds\":" << elapsed
        << ",\"currentTownId\":" << snapshot.currentTown << ",\"life\":" << snapshot.lifeJson
        << ",\"supper\":{\"crop\":" << Quote(snapshot.mealCrop==1?"squash":snapshot.mealCrop==0?"radish":"none")
        << ",\"day\":" << snapshot.mealDay << ",\"ready\":" << snapshot.mealReady
        << ",\"served\":" << snapshot.mealsServed << "}"
        << ",\"camera\":{\"zoom\":" << JsonNumber(snapshot.cameraZoom)
        << ",\"targetZoom\":" << JsonNumber(snapshot.cameraTargetZoom)
        << ",\"defaultZoom\":1.5,\"minimumZoom\":0.65,\"maximumZoom\":2.4,\"projection\":"
           "\"orthographic-quarter\"}"
        << ",\"world\":{\"continuous\":true,\"minX\":-2100,\"maxX\":2100,\"minY\":-1800,\"maxY\":"
           "1800}"
        << ",\"totals\":{\"npcCount\":" << presentNpcs
        << ",\"registeredNpcCount\":" << snapshot.npcs.size()
        << ",\"loadedMonsterCount\":" << loadedMonsters << ",\"murderCount\":";
    unsigned long long murders = 0, rumors = 0;
    for (const auto &total : data.totals)
    {
        murders += total.murders;
        rumors += total.rumors;
    }
    out << murders << ",\"rumorCount\":" << rumors << "}"
        << ",\"player\":{\"level\":" << snapshot.playerLevel
        << ",\"experience\":" << snapshot.playerExperience << ",\"coins\":" << snapshot.playerCoins
        << ",\"weapon\":" << snapshot.playerWeapon
        << ",\"completedQuests\":" << snapshot.completedQuests << ",\"ending\":" << snapshot.ending
        << ",\"health\":" << JsonNumber(snapshot.playerHealth)
        << ",\"x\":" << JsonNumber(snapshot.playerX) << ",\"y\":" << JsonNumber(snapshot.playerY)
        << ",\"gameHour\":" << JsonNumber(snapshot.gameHour)
        << "},\"ui\":{\"tutorialStage\":" << snapshot.tutorialStage
        << ",\"title\":" << snapshot.title << ",\"presentation\":" << snapshot.presentation
        << ",\"interior\":" << snapshot.interior << ",\"focus\":" << Quote(snapshot.focus)
        << ",\"tutorialPage\":" << snapshot.tutorialPage
        << ",\"journalOpen\":" << snapshot.journalOpen << ",\"modalOpen\":" << snapshot.modalOpen
        << ",\"resetPending\":" << snapshot.resetPending << ",\"helpOpen\":" << snapshot.helpOpen
        << ",\"timeScale\":" << snapshot.timeScale << ",\"exitPending\":" << snapshot.exitPending
        << ",\"navigation\":{\"active\":" << snapshot.hasNavigation
        << ",\"destinationTownId\":" << snapshot.destinationTown
        << ",\"targetX\":" << JsonNumber(snapshot.targetX)
        << ",\"targetY\":" << JsonNumber(snapshot.targetY)
        << ",\"label\":" << Quote(snapshot.navigationLabel) << "}"
        << ",\"notice\":" << Quote(snapshot.notice) << ",\"speaker\":" << Quote(snapshot.speaker)
        << ",\"dialogue\":" << Quote(snapshot.dialogue)
        << ",\"objective\":" << Quote(snapshot.objective) << ",\"options\":[";
    for (std::size_t i = 0; i < snapshot.options.size(); ++i)
    {
        if (i)
        {
            out << ',';
        }
        out << Quote(snapshot.options[i]);
    }
    out << "]},\"npcs\":[";
    bool separator = false;
    for (const auto &npc : snapshot.npcs)
    {
        if (separator)
        {
            out << ',';
        }
        separator = true;
        out << "{\"id\":" << Quote(npc.id) << ",\"name\":" << Quote(npc.name)
            << ",\"personId\":" << Quote(npc.personId) << ",\"age\":" << npc.age
            << ",\"generation\":" << npc.generation << ",\"affinity\":" << npc.affinity
            << ",\"trust\":" << npc.trust << ",\"familiarity\":" << npc.familiarity
            << ",\"relationship\":" << npc.relationship << ",\"townId\":" << npc.townId
            << ",\"status\":" << Quote(npc.status) << ",\"questTitle\":" << Quote(npc.questTitle)
            << ",\"homeAddress\":" << Quote(npc.homeAddress)
            << ",\"activity\":" << Quote(npc.activity) << ",\"homeX\":" << JsonNumber(npc.homeX)
            << ",\"homeY\":" << JsonNumber(npc.homeY)
            << ",\"destinationX\":" << JsonNumber(npc.destinationX)
            << ",\"destinationY\":" << JsonNumber(npc.destinationY) << ",\"moving\":" << npc.moving
            << ",\"atHome\":" << npc.atHome << ",\"questGoal\":" << Quote(npc.questGoal)
            << ",\"questStage\":" << npc.questStage << ",\"questDone\":" << npc.questDone
            << ",\"questTotal\":" << npc.questTotal << ",\"choice\":" << npc.choice
            << ",\"x\":" << JsonNumber(npc.x) << ",\"y\":" << JsonNumber(npc.y)
            << ",\"actorPresent\":" << npc.actorPresent << ",\"enabled\":" << npc.enabled
            << ",\"visible\":" << npc.visible << ",\"health\":";
        if (npc.health < 0)
        {
            out << "null";
        }
        else
        {
            out << JsonNumber(npc.health);
        }
        out << ",\"alive\":";
        if (npc.alive < 0)
        {
            out << "null";
        }
        else
        {
            out << (npc.alive != 0);
        }
        out << '}';
    }
    out << "],\"towns\":[";
    separator = false;
    for (const auto &town : snapshot.towns)
    {
        if (town.id < 0 || town.id >= 5)
        {
            continue;
        }
        if (separator)
        {
            out << ',';
        }
        separator = true;
        int recentMurders = 0, recentRumors = 0;
        for (const auto &event : data.events)
        {
            if (event.town == town.id && elapsed - event.elapsed <= 300)
            {
                if (event.type == WorldEventType::Murder)
                {
                    ++recentMurders;
                }
                if (event.type == WorldEventType::Rumor)
                {
                    ++recentRumors;
                }
            }
        }
        const int knownThreat = town.monsterCount > 0 ? town.monsterCount * 8 : 0;
        const int tension =
            (std::max)(0,
                       (std::min)(100,
                                  knownThreat + recentMurders * 60 + recentRumors * 12 -
                                      town.completedQuests * 5));
        const char *mood = snapshot.socialMode
                               ? (town.relationshipScore >= 60   ? "익숙한 이웃"
                                  : town.relationshipScore >= 30 ? "도움을 나누는 중"
                                  : town.knownPeople > 0         ? "서로 알아가는 중"
                                                                 : "첫 인사를 기다림")
                           : recentMurders         ? "흉흉함"
                           : recentRumors          ? "술렁임"
                           : knownThreat           ? "경계 중"
                           : town.completedQuests  ? "온기"
                           : town.monsterCount < 0 ? "미관측"
                                                   : "평온";
        const auto &total = data.totals[town.id];
        out << "{\"id\":" << town.id << ",\"name\":" << Quote(town.name)
            << ",\"disposition\":" << Quote(town.disposition) << ",\"mood\":" << Quote(mood)
            << ",\"tension\":" << tension << ",\"loaded\":" << town.loaded
            << ",\"npcCount\":" << town.npcCount << ",\"enabledNpcCount\":" << town.enabledNpcCount
            << ",\"relationshipScore\":" << town.relationshipScore
            << ",\"knownPeople\":" << town.knownPeople
            << ",\"completedQuests\":" << town.completedQuests << ",\"monsterCount\":";
        if (town.monsterCount < 0)
        {
            out << "null";
        }
        else
        {
            out << town.monsterCount;
        }
        out << ",\"monsterCapacity\":";
        if (town.monsterCapacity < 0)
        {
            out << "null";
        }
        else
        {
            out << town.monsterCapacity;
        }
        out << ",\"observedAtSeconds\":";
        if (town.observedAt < 0)
        {
            out << "null";
        }
        else
        {
            out << town.observedAt;
        }
        out << ",\"recentMurders\":" << recentMurders << ",\"recentRumors\":" << recentRumors
            << ",\"murderCount\":" << total.murders << ",\"rumorCount\":" << total.rumors
            << ",\"defeatedCount\":" << total.defeats << ",\"moodReason\":"
            << Quote("마지막 몹 관측 + 최근 보유 사건 중 5분 내 살인·소문 + 완료 의뢰") << '}';
    }
    out << "],\"monsters\":[";
    separator = false;
    for (const auto &monster : snapshot.monsters)
    {
        if (separator)
        {
            out << ',';
        }
        separator = true;
        out << "{\"id\":" << Quote(monster.id) << ",\"townId\":" << snapshot.currentTown
            << ",\"health\":" << JsonNumber(monster.health)
            << ",\"respawnSeconds\":" << JsonNumber(monster.respawnSeconds)
            << ",\"x\":" << JsonNumber(monster.x) << ",\"y\":" << JsonNumber(monster.y)
            << ",\"enabled\":" << monster.enabled << "}";
    }
    out << "],\"events\":[";
    const auto eventArrayBegin = static_cast<std::streamoff>(out.tellp());
    separator = false;
    for (const auto &event : data.events)
    {
        if (separator)
        {
            out << ',';
        }
        separator = true;
        out << event.json;
    }
    const auto eventArrayEnd = static_cast<std::streamoff>(out.tellp());
    out << "],\"logging\":{\"eventsActive\":" << data.eventLogging
        << ",\"statesActive\":" << data.stateLogging << ",\"eventsBytes\":" << data.eventBytes
        << ",\"statesBytes\":" << data.stateBytes
        << "},\"retention\":{\"eventLimit\":500,\"droppedEvents\":" << data.droppedEvents
        << ",\"lastEventId\":" << data.eventSequence
        << "},\"capabilities\":{\"npcCombat\":false,\"offscreenMonsterSimulation\":false,"
           "\"eventIngestion\":\"game-thread\",\"transport\":\"http-json-polling\","
           "\"control\":\"queued-input-v1\"}}";
    data.state = out.str();

    const auto now = Clock::now();
    if (now - data.lastStateLog >= std::chrono::seconds(2))
    {
        // Events already have their own log; do not repeat 500 events in each disk snapshot.
        const std::string compact =
            data.state.substr(0, static_cast<std::size_t>(eventArrayBegin)) +
            data.state.substr(static_cast<std::size_t>(eventArrayEnd));
        data.WriteLog(
            data.stateLog, data.stateLogging, data.stateBytes, 128ull * 1024 * 1024, compact);
        data.lastStateLog = now;
    }
    if (now - data.lastFlush >= std::chrono::seconds(5))
    {
        data.eventLog.flush();
        data.stateLog.flush();
        data.lastFlush = now;
    }
}
} // namespace game
