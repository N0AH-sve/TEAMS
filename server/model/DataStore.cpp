#include "DataStore.hpp"

#include <algorithm>
#include <ranges>
#include <string>
#include <unordered_map>
#include <vector>

#include "Channel.hpp"
#include "PrivateMessage.hpp"
#include "Reply.hpp"
#include "Team.hpp"
#include "Thread.hpp"
#include "User.hpp"

namespace {
bool containsId(const std::vector<std::string>& values, const std::string& id) {
    return std::ranges::find(values, id) != values.end();
}

void eraseId(std::vector<std::string>& values, const std::string& id) {
    std::erase(values, id);
}
}  // namespace

const std::unordered_map<std::string, User>& DataStore::getUsers() const {
    return users;
}

const std::unordered_map<std::string, Team>& DataStore::getTeams() const {
    return teams;
}

const std::unordered_map<std::string, Channel>& DataStore::getChannels() const {
    return channels;
}

const std::unordered_map<std::string, Thread>& DataStore::getThreads() const {
    return threads;
}

const std::unordered_map<std::string, Reply>& DataStore::getReplies() const {
    return replies;
}

const std::vector<PrivateMessage>& DataStore::getMessages() const {
    return messages;
}

void DataStore::setUsers(
    const std::unordered_map<std::string, User>& newUsers) {
    users = newUsers;
}

void DataStore::setTeams(
    const std::unordered_map<std::string, Team>& newTeams) {
    teams = newTeams;
}

void DataStore::setChannels(
    const std::unordered_map<std::string, Channel>& newChannels) {
    channels = newChannels;
}

void DataStore::setThreads(
    const std::unordered_map<std::string, Thread>& newThreads) {
    threads = newThreads;
}

void DataStore::setReplies(
    const std::unordered_map<std::string, Reply>& newReplies) {
    replies = newReplies;
}

void DataStore::setMessages(const std::vector<PrivateMessage>& newMessages) {
    messages = newMessages;
}

std::optional<std::reference_wrapper<User>> DataStore::findUserById(
    const std::string& id) {
    const auto it = users.find(id);
    if (it == users.end()) {
        return std::nullopt;
    }
    return std::ref(it->second);
}

std::optional<std::reference_wrapper<User>> DataStore::findUserByName(
    const std::string& name) {
    for (auto& user : users | std::views::values) {
        if (user.name == name) {
            return std::ref(user);
        }
    }
    return std::nullopt;
}

std::optional<std::reference_wrapper<Team>> DataStore::findTeamById(
    const std::string& id) {
    const auto it = teams.find(id);
    if (it == teams.end()) {
        return std::nullopt;
    }
    return std::ref(it->second);
}

std::optional<std::reference_wrapper<Team>> DataStore::findTeamByName(
    const std::string& name) {
    for (auto& team : teams | std::views::values) {
        if (team.name == name) {
            return std::ref(team);
        }
    }
    return std::nullopt;
}

std::optional<std::reference_wrapper<Channel>> DataStore::findChannelById(
    const std::string& id) {
    const auto it = channels.find(id);
    if (it == channels.end()) {
        return std::nullopt;
    }
    return std::ref(it->second);
}

std::optional<std::reference_wrapper<Channel>> DataStore::findChannelByName(
    const std::string& name, const std::string& teamId) {
    for (auto& channel : channels | std::views::values) {
        if (channel.name == name && channel.team_uuid == teamId) {
            return std::ref(channel);
        }
    }
    return std::nullopt;
}

std::vector<std::reference_wrapper<Channel>> DataStore::getChannelsByTeam(
    const std::string& teamId) {
    std::vector<std::reference_wrapper<Channel>> teamChannels;

    for (auto& channel : channels | std::views::values) {
        if (channel.team_uuid == teamId) {
            teamChannels.emplace_back(channel);
        }
    }
    return teamChannels;
}

std::optional<std::reference_wrapper<Thread>> DataStore::findThreadById(
    const std::string& id) {
    const auto it = threads.find(id);
    if (it == threads.end()) {
        return std::nullopt;
    }
    return std::ref(it->second);
}

std::vector<std::reference_wrapper<Thread>> DataStore::getThreadsByChannel(
    const std::string& channelId) {
    std::vector<std::reference_wrapper<Thread>> channelThreads;

    for (auto& thread : threads | std::views::values) {
        if (thread.channel_uuid == channelId) {
            channelThreads.emplace_back(thread);
        }
    }
    return channelThreads;
}

std::optional<std::reference_wrapper<Reply>> DataStore::findReplyById(
    const std::string& id) {
    const auto it = replies.find(id);
    if (it == replies.end()) {
        return std::nullopt;
    }
    return std::ref(it->second);
}

std::vector<std::reference_wrapper<Reply>> DataStore::getRepliesByThread(
    const std::string& threadId) {
    std::vector<std::reference_wrapper<Reply>> threadReplies;

    for (auto& reply : replies | std::views::values) {
        if (reply.thread_uuid == threadId) {
            threadReplies.emplace_back(reply);
        }
    }
    return threadReplies;
}

std::vector<PrivateMessage> DataStore::getMessagesBetweenUsers(
    const std::string& userId1, const std::string& userId2) const {
    std::vector<PrivateMessage> filtered;

    for (const auto& message : messages) {
        const bool firstToSecond =
            message.sender_uuid == userId1 && message.receiver_uuid == userId2;
        const bool secondToFirst =
            message.sender_uuid == userId2 && message.receiver_uuid == userId1;
        if (firstToSecond || secondToFirst) {
            filtered.push_back(message);
        }
    }
    return filtered;
}

std::vector<PrivateMessage> DataStore::getUserMessages(
    const std::string& userId) const {
    std::vector<PrivateMessage> filtered;

    for (const auto& message : messages) {
        if (message.sender_uuid == userId || message.receiver_uuid == userId) {
            filtered.push_back(message);
        }
    }
    return filtered;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
bool DataStore::isInTeam(const std::string& userId, const std::string& teamId) {
    const auto team = findTeamById(teamId);
    if (!team) {
        return false;
    }
    return std::ranges::find(team->get().user_uuids, userId) !=
           team->get().user_uuids.end();
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
bool DataStore::isChannelInTeam(const std::string& channelId,
                                const std::string& teamId) {
    const auto channel = findChannelById(channelId);
    if (!channel) {
        return false;
    }
    return channel->get().team_uuid == teamId;
}

std::vector<std::reference_wrapper<User>> DataStore::getUsersByTeam(
    const std::string& teamId) {
    std::vector<std::reference_wrapper<User>> teamUsers;
    const auto team = findTeamById(teamId);

    if (!team) {
        return teamUsers;
    }

    for (const auto& userId : team->get().user_uuids) {
        if (const auto user = findUserById(userId)) {
            teamUsers.emplace_back(user->get());
        }
    }
    return teamUsers;
}

std::vector<Team> DataStore::getTeamsByUser(const std::string& userUuid) const {
    std::vector<Team> subscribedTeams;
    auto userOpt = const_cast<DataStore*>(this)->findUserById(userUuid);

    if (!userOpt) {
        return subscribedTeams;
    }
    for (const auto& teamUuid : userOpt->get().team_uuids) {
        auto teamOpt = const_cast<DataStore*>(this)->findTeamById(teamUuid);
        if (teamOpt) {
            subscribedTeams.push_back(teamOpt->get());
        }
    }
    return subscribedTeams;
}

std::vector<std::reference_wrapper<Team>> DataStore::getUserTeams(
    const std::string& userId) {
    std::vector<std::reference_wrapper<Team>> userTeams;
    const auto user = findUserById(userId);

    if (!user) {
        return userTeams;
    }

    for (const auto& teamId : user->get().team_uuids) {
        if (const auto team = findTeamById(teamId)) {
            userTeams.emplace_back(team->get());
        }
    }
    return userTeams;
}

bool DataStore::addUser(const User& user) {
    if (user.uuid.empty() || users.contains(user.uuid)) {
        return false;
    }
    users[user.uuid] = user;
    return true;
}

bool DataStore::addTeam(const Team& team) {
    if (team.uuid.empty() || teams.contains(team.uuid)) {
        return false;
    }
    teams[team.uuid] = team;
    return true;
}

bool DataStore::addChannel(const Channel& channel) {
    if (channel.uuid.empty() || channel.team_uuid.empty() ||
        channels.contains(channel.uuid)) {
        return false;
    }

    const auto team = findTeamById(channel.team_uuid);
    if (!team) {
        return false;
    }

    channels[channel.uuid] = channel;
    if (!containsId(team->get().channel_uuids, channel.uuid)) {
        team->get().channel_uuids.push_back(channel.uuid);
    }
    return true;
}

bool DataStore::addThread(const Thread& thread) {
    if (thread.uuid.empty() || thread.channel_uuid.empty() ||
        threads.contains(thread.uuid)) {
        return false;
    }

    const auto channel = findChannelById(thread.channel_uuid);
    if (!channel) {
        return false;
    }

    threads[thread.uuid] = thread;
    if (!containsId(channel->get().thread_uuids, thread.uuid)) {
        channel->get().thread_uuids.push_back(thread.uuid);
    }
    return true;
}

bool DataStore::addReply(const std::string& replyId, const Reply& reply) {
    if (replyId.empty() || reply.thread_uuid.empty() ||
        replies.contains(replyId)) {
        return false;
    }

    const auto thread = findThreadById(reply.thread_uuid);
    if (!thread) {
        return false;
    }

    replies[replyId] = reply;
    if (!containsId(thread->get().reply_ids, replyId)) {
        thread->get().reply_ids.push_back(replyId);
    }
    return true;
}

bool DataStore::addPrivateMessage(const PrivateMessage& message) {
    if (!users.contains(message.sender_uuid) ||
        !users.contains(message.receiver_uuid)) {
        return false;
    }
    messages.push_back(message);
    return true;
}

bool DataStore::removeUser(const std::string& userId) {
    if (!users.contains(userId)) {
        return false;
    }

    for (auto& team : teams | std::views::values) {
        eraseId(team.user_uuids, userId);
    }

    std::erase_if(messages, [&](const PrivateMessage& message) {
        return message.sender_uuid == userId || message.receiver_uuid == userId;
    });

    users.erase(userId);
    return true;
}

bool DataStore::removeTeam(const std::string& teamId) {
    const auto team = findTeamById(teamId);
    if (!team) {
        return false;
    }

    for (const auto channelIds = team->get().channel_uuids;
         const auto& channelId : channelIds) {
        removeChannel(channelId);
    }

    for (const auto& userId : team->get().user_uuids) {
        if (const auto user = findUserById(userId)) {
            eraseId(user->get().team_uuids, teamId);
        }
    }

    teams.erase(teamId);
    return true;
}

bool DataStore::removeChannel(const std::string& channelId) {
    const auto channel = findChannelById(channelId);
    if (!channel) {
        return false;
    }

    for (const auto threadIds = channel->get().thread_uuids;
         const auto& threadId : threadIds) {
        removeThread(threadId);
    }

    if (const auto team = findTeamById(channel->get().team_uuid)) {
        eraseId(team->get().channel_uuids, channelId);
    }

    channels.erase(channelId);
    return true;
}

bool DataStore::removeThread(const std::string& threadId) {
    const auto thread = findThreadById(threadId);
    if (!thread) {
        return false;
    }

    for (const auto& replyId : thread->get().reply_ids) {
        replies.erase(replyId);
    }
    std::erase_if(replies, [&](const auto& entry) {
        return entry.second.thread_uuid == threadId;
    });

    if (const auto channel = findChannelById(thread->get().channel_uuid)) {
        eraseId(channel->get().thread_uuids, threadId);
    }

    threads.erase(threadId);
    return true;
}

bool DataStore::removeReply(const std::string& replyId) {
    const auto reply = findReplyById(replyId);
    if (!reply) {
        return false;
    }

    if (const auto thread = findThreadById(reply->get().thread_uuid)) {
        eraseId(thread->get().reply_ids, replyId);
    }

    replies.erase(replyId);
    return true;
}

bool DataStore::subscribeUserToTeam(const std::string& userId,
                                    const std::string& teamId) {
    const auto user = findUserById(userId);
    const auto team = findTeamById(teamId);

    if (!user || !team) {
        return false;
    }

    if (!containsId(user->get().team_uuids, teamId)) {
        user->get().team_uuids.push_back(teamId);
    }
    if (!containsId(team->get().user_uuids, userId)) {
        team->get().user_uuids.push_back(userId);
    }
    return true;
}

bool DataStore::unsubscribeUserFromTeam(const std::string& userId,
                                        const std::string& teamId) {
    const auto user = findUserById(userId);
    const auto team = findTeamById(teamId);

    if (!user || !team) {
        return false;
    }

    const bool wasInUser = containsId(user->get().team_uuids, teamId);
    const bool wasInTeam = containsId(team->get().user_uuids, userId);
    eraseId(user->get().team_uuids, teamId);
    eraseId(team->get().user_uuids, userId);
    return wasInUser || wasInTeam;
}
