#pragma once

#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "Channel.hpp"
#include "PrivateMessage.hpp"
#include "Reply.hpp"
#include "Team.hpp"
#include "Thread.hpp"
#include "User.hpp"

class DataStore {
  public:
    const std::unordered_map<std::string, User>& getUsers() const;
    const std::unordered_map<std::string, Team>& getTeams() const;
    const std::unordered_map<std::string, Channel>& getChannels() const;
    const std::unordered_map<std::string, Thread>& getThreads() const;
    const std::unordered_map<std::string, Reply>& getReplies() const;
    const std::vector<PrivateMessage>& getMessages() const;

    void setUsers(const std::unordered_map<std::string, User>& newUsers);
    void setTeams(const std::unordered_map<std::string, Team>& newTeams);
    void setChannels(
        const std::unordered_map<std::string, Channel>& newChannels);
    void setThreads(const std::unordered_map<std::string, Thread>& newThreads);
    void setReplies(const std::unordered_map<std::string, Reply>& newReplies);
    void setMessages(const std::vector<PrivateMessage>& newMessages);

    std::optional<std::reference_wrapper<User>> findUserById(
        const std::string& id);
    std::optional<std::reference_wrapper<User>> findUserByName(
        const std::string& name);

    std::optional<std::reference_wrapper<Team>> findTeamById(
        const std::string& id);
    std::optional<std::reference_wrapper<Team>> findTeamByName(
        const std::string& name);

    std::optional<std::reference_wrapper<Channel>> findChannelById(
        const std::string& id);
    std::optional<std::reference_wrapper<Channel>> findChannelByName(
        const std::string& name, const std::string& teamId);
    std::vector<std::reference_wrapper<Channel>> getChannelsByTeam(
        const std::string& teamId);

    std::optional<std::reference_wrapper<Thread>> findThreadById(
        const std::string& id);
    std::vector<std::reference_wrapper<Thread>> getThreadsByChannel(
        const std::string& channelId);

    std::optional<std::reference_wrapper<Reply>> findReplyById(
        const std::string& id);
    std::vector<std::reference_wrapper<Reply>> getRepliesByThread(
        const std::string& threadId);

    std::vector<PrivateMessage> getMessagesBetweenUsers(
        const std::string& userId1, const std::string& userId2) const;
    std::vector<PrivateMessage> getUserMessages(
        const std::string& userId) const;

    bool isInTeam(const std::string& userId, const std::string& teamId);
    bool isChannelInTeam(const std::string& channelId,
                         const std::string& teamId);

    std::vector<Team> getTeamsByUser(const std::string& userUuid) const;
    std::vector<std::reference_wrapper<User>> getUsersByTeam(
        const std::string& teamId);
    std::vector<std::reference_wrapper<Team>> getUserTeams(
        const std::string& userId);

    bool addUser(const User& user);
    bool addTeam(const Team& team);
    bool addChannel(const Channel& channel);
    bool addThread(const Thread& thread);
    bool addReply(const std::string& replyId, const Reply& reply);
    bool addPrivateMessage(const PrivateMessage& message);

    bool removeUser(const std::string& userId);
    bool removeTeam(const std::string& teamId);
    bool removeChannel(const std::string& channelId);
    bool removeThread(const std::string& threadId);
    bool removeReply(const std::string& replyId);

    bool subscribeUserToTeam(const std::string& userId,
                             const std::string& teamId);
    bool unsubscribeUserFromTeam(const std::string& userId,
                                 const std::string& teamId);

  private:
    std::unordered_map<std::string, User> users;
    std::unordered_map<std::string, Team> teams;
    std::unordered_map<std::string, Channel> channels;
    std::unordered_map<std::string, Thread> threads;
    std::unordered_map<std::string, Reply> replies;
    std::vector<PrivateMessage> messages;
};
