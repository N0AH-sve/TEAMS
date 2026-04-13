#include "DataStore.hpp"

#include <algorithm>
#include <memory>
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

const std::unordered_map<std::string, std::shared_ptr<User>>&
DataStore::getUsers() const {
    return users;
}

const std::unordered_map<std::string, std::shared_ptr<Team>>&
DataStore::getTeams() const {
    return teams;
}

const std::unordered_map<std::string, std::shared_ptr<Channel>>&
DataStore::getChannels() const {
    return channels;
}

const std::unordered_map<std::string, std::shared_ptr<Thread>>&
DataStore::getThreads() const {
    return threads;
}

const std::unordered_map<std::string, std::shared_ptr<Reply>>&
DataStore::getReplies() const {
    return replies;
}

const std::vector<PrivateMessage>& DataStore::getMessages() const {
    return messages;
}

void DataStore::setUsers(
    const std::unordered_map<std::string, std::shared_ptr<User>>& newUsers) {
    users = newUsers;
}

void DataStore::setTeams(
    const std::unordered_map<std::string, std::shared_ptr<Team>>& newTeams) {
    teams = newTeams;
}

void DataStore::setChannels(
    const std::unordered_map<std::string, std::shared_ptr<Channel>>&
        newChannels) {
    channels = newChannels;
}

void DataStore::setThreads(
    const std::unordered_map<std::string, std::shared_ptr<Thread>>&
        newThreads) {
    threads = newThreads;
}

void DataStore::setReplies(
    const std::unordered_map<std::string, std::shared_ptr<Reply>>& newReplies) {
    replies = newReplies;
}

void DataStore::setMessages(const std::vector<PrivateMessage>& newMessages) {
    messages = newMessages;
}

std::shared_ptr<User> DataStore::findUserById(const std::string& id) {
    const auto it = users.find(id);
    if (it == users.end()) {
        return nullptr;
    }
    return it->second;
}

std::shared_ptr<User> DataStore::findUserByName(const std::string& name) {
    for (const auto& user : users | std::views::values) {
        if (user && user->name == name) {
            return user;
        }
    }
    return nullptr;
}

bool DataStore::userExists(const std::string& userId) const {
    return users.contains(userId);
}

std::shared_ptr<Team> DataStore::findTeamById(const std::string& id) {
    const auto it = teams.find(id);
    if (it == teams.end()) {
        return nullptr;
    }
    return it->second;
}

std::shared_ptr<Team> DataStore::findTeamByName(const std::string& name) {
    for (const auto& team : teams | std::views::values) {
        if (team && team->name == name) {
            return team;
        }
    }
    return nullptr;
}

bool DataStore::teamExists(const std::string& teamId) const {
    return teams.contains(teamId);
}

std::shared_ptr<Channel> DataStore::findChannelById(const std::string& id) {
    const auto it = channels.find(id);
    if (it == channels.end()) {
        return nullptr;
    }
    return it->second;
}

std::shared_ptr<Channel> DataStore::findChannelByName(
    const std::string& name, const std::string& teamId) {
    for (const auto& channel : channels | std::views::values) {
        if (channel && channel->name == name && channel->team_uuid == teamId) {
            return channel;
        }
    }
    return nullptr;
}

bool DataStore::channelExists(const std::string& channelId) const {
    return channels.contains(channelId);
}

std::vector<std::shared_ptr<Channel>> DataStore::getChannelsByTeam(
    const std::string& teamId) {
    std::vector<std::shared_ptr<Channel>> teamChannels;

    for (const auto& channel : channels | std::views::values) {
        if (channel && channel->team_uuid == teamId) {
            teamChannels.push_back(channel);
        }
    }
    return teamChannels;
}

std::shared_ptr<Thread> DataStore::findThreadById(const std::string& id) {
    const auto it = threads.find(id);
    if (it == threads.end()) {
        return nullptr;
    }
    return it->second;
}

bool DataStore::threadExists(const std::string& threadId) const {
    return threads.contains(threadId);
}

std::vector<std::shared_ptr<Thread>> DataStore::getThreadsByChannel(
    const std::string& channelId) {
    std::vector<std::shared_ptr<Thread>> channelThreads;

    for (const auto& thread : threads | std::views::values) {
        if (thread && thread->channel_uuid == channelId) {
            channelThreads.push_back(thread);
        }
    }
    return channelThreads;
}

std::shared_ptr<Reply> DataStore::findReplyById(const std::string& id) {
    const auto it = replies.find(id);
    if (it == replies.end()) {
        return nullptr;
    }
    return it->second;
}

bool DataStore::replyExists(const std::string& replyId) const {
    return replies.contains(replyId);
}

std::vector<std::shared_ptr<Reply>> DataStore::getRepliesByThread(
    const std::string& threadId) {
    std::vector<std::shared_ptr<Reply>> threadReplies;

    for (const auto& reply : replies | std::views::values) {
        if (reply && reply->thread_uuid == threadId) {
            threadReplies.push_back(reply);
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
    return std::ranges::find(team->user_uuids, userId) !=
           team->user_uuids.end();
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
bool DataStore::isChannelInTeam(const std::string& channelId,
                                const std::string& teamId) {
    const auto channel = findChannelById(channelId);
    if (!channel) {
        return false;
    }
    return channel->team_uuid == teamId;
}

std::vector<std::shared_ptr<User>> DataStore::getUsersByTeam(
    const std::string& teamId) {
    std::vector<std::shared_ptr<User>> teamUsers;
    const auto team = findTeamById(teamId);

    if (!team) {
        return teamUsers;
    }

    for (const auto& userId : team->user_uuids) {
        if (const auto user = findUserById(userId)) {
            teamUsers.push_back(user);
        }
    }
    return teamUsers;
}

std::vector<std::shared_ptr<Team>> DataStore::getUserTeams(
    const std::string& userId) {
    std::vector<std::shared_ptr<Team>> userTeams;
    const auto user = findUserById(userId);

    if (!user) {
        return userTeams;
    }

    for (const auto& teamId : user->team_uuids) {
        if (const auto team = findTeamById(teamId)) {
            userTeams.push_back(team);
        }
    }
    return userTeams;
}

bool DataStore::addUser(const std::shared_ptr<User>& user) {
    if (!user || user->uuid.empty() || userExists(user->uuid)) {
        return false;
    }
    users[user->uuid] = user;
    return true;
}

bool DataStore::addTeam(const std::shared_ptr<Team>& team) {
    if (!team || team->uuid.empty() || teamExists(team->uuid)) {
        return false;
    }
    teams[team->uuid] = team;
    return true;
}

bool DataStore::addChannel(const std::shared_ptr<Channel>& channel) {
    if (!channel || channel->uuid.empty() || channel->team_uuid.empty() ||
        channelExists(channel->uuid)) {
        return false;
    }

    const auto team = findTeamById(channel->team_uuid);
    if (!team) {
        return false;
    }

    channels[channel->uuid] = channel;
    if (!containsId(team->channel_uuids, channel->uuid)) {
        team->channel_uuids.push_back(channel->uuid);
    }
    return true;
}

bool DataStore::addThread(const std::shared_ptr<Thread>& thread) {
    if (!thread || thread->uuid.empty() || thread->channel_uuid.empty() ||
        threadExists(thread->uuid)) {
        return false;
    }

    const auto channel = findChannelById(thread->channel_uuid);
    if (!channel) {
        return false;
    }

    threads[thread->uuid] = thread;
    if (!containsId(channel->thread_uuids, thread->uuid)) {
        channel->thread_uuids.push_back(thread->uuid);
    }
    return true;
}

bool DataStore::addReply(const std::string& replyId,
                         const std::shared_ptr<Reply>& reply) {
    if (!reply || replyId.empty() || reply->thread_uuid.empty() ||
        replyExists(replyId)) {
        return false;
    }

    const auto thread = findThreadById(reply->thread_uuid);
    if (!thread) {
        return false;
    }

    replies[replyId] = reply;
    if (!containsId(thread->reply_ids, replyId)) {
        thread->reply_ids.push_back(replyId);
    }
    return true;
}

bool DataStore::addPrivateMessage(const PrivateMessage& message) {
    if (!userExists(message.sender_uuid) ||
        !userExists(message.receiver_uuid)) {
        return false;
    }
    messages.push_back(message);
    return true;
}

bool DataStore::removeUser(const std::string& userId) {
    if (!userExists(userId)) {
        return false;
    }

    for (const auto& team : teams | std::views::values) {
        if (team) {
            eraseId(team->user_uuids, userId);
        }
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

    for (const auto channelIds = team->channel_uuids;
         const auto& channelId : channelIds) {
        removeChannel(channelId);
    }

    for (const auto& userId : team->user_uuids) {
        if (const auto user = findUserById(userId)) {
            eraseId(user->team_uuids, teamId);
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

    for (const auto threadIds = channel->thread_uuids;
         const auto& threadId : threadIds) {
        removeThread(threadId);
    }

    if (const auto team = findTeamById(channel->team_uuid)) {
        eraseId(team->channel_uuids, channelId);
    }

    channels.erase(channelId);
    return true;
}

bool DataStore::removeThread(const std::string& threadId) {
    const auto thread = findThreadById(threadId);
    if (!thread) {
        return false;
    }

    for (const auto& replyId : thread->reply_ids) {
        replies.erase(replyId);
    }
    std::erase_if(replies, [&](const auto& entry) {
        return entry.second && entry.second->thread_uuid == threadId;
    });

    if (const auto channel = findChannelById(thread->channel_uuid)) {
        eraseId(channel->thread_uuids, threadId);
    }

    threads.erase(threadId);
    return true;
}

bool DataStore::removeReply(const std::string& replyId) {
    const auto reply = findReplyById(replyId);
    if (!reply) {
        return false;
    }

    if (const auto thread = findThreadById(reply->thread_uuid)) {
        eraseId(thread->reply_ids, replyId);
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

    if (!containsId(user->team_uuids, teamId)) {
        user->team_uuids.push_back(teamId);
    }
    if (!containsId(team->user_uuids, userId)) {
        team->user_uuids.push_back(userId);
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

    const bool wasInUser = containsId(user->team_uuids, teamId);
    const bool wasInTeam = containsId(team->user_uuids, userId);
    eraseId(user->team_uuids, teamId);
    eraseId(team->user_uuids, userId);
    return wasInUser || wasInTeam;
}
