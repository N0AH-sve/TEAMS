#pragma once

#include <memory>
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
    const std::unordered_map<std::string, std::shared_ptr<User>>& getUsers()
        const;
    const std::unordered_map<std::string, std::shared_ptr<Team>>& getTeams()
        const;
    const std::unordered_map<std::string, std::shared_ptr<Channel>>&
    getChannels() const;
    const std::unordered_map<std::string, std::shared_ptr<Thread>>& getThreads()
        const;
    const std::unordered_map<std::string, std::shared_ptr<Reply>>& getReplies()
        const;
    const std::vector<PrivateMessage>& getMessages() const;

    void setUsers(
        const std::unordered_map<std::string, std::shared_ptr<User>>& newUsers);
    void setTeams(
        const std::unordered_map<std::string, std::shared_ptr<Team>>& newTeams);
    void setChannels(
        const std::unordered_map<std::string, std::shared_ptr<Channel>>&
            newChannels);
    void setThreads(
        const std::unordered_map<std::string, std::shared_ptr<Thread>>&
            newThreads);
    void setReplies(
        const std::unordered_map<std::string, std::shared_ptr<Reply>>&
            newReplies);
    void setMessages(const std::vector<PrivateMessage>& newMessages);

    std::shared_ptr<User> findUserById(const std::string& id);
    std::shared_ptr<User> findUserByName(const std::string& name);
    bool userExists(const std::string& userId) const;

    std::shared_ptr<Team> findTeamById(const std::string& id);
    std::shared_ptr<Team> findTeamByName(const std::string& name);
    bool teamExists(const std::string& teamId) const;

    std::shared_ptr<Channel> findChannelById(const std::string& id);
    std::shared_ptr<Channel> findChannelByName(const std::string& name,
                                               const std::string& teamId);
    bool channelExists(const std::string& channelId) const;
    std::vector<std::shared_ptr<Channel>> getChannelsByTeam(
        const std::string& teamId);

    std::shared_ptr<Thread> findThreadById(const std::string& id);
    bool threadExists(const std::string& threadId) const;
    std::vector<std::shared_ptr<Thread>> getThreadsByChannel(
        const std::string& channelId);

    std::shared_ptr<Reply> findReplyById(const std::string& id);
    bool replyExists(const std::string& replyId) const;
    std::vector<std::shared_ptr<Reply>> getRepliesByThread(
        const std::string& threadId);

    std::vector<PrivateMessage> getMessagesBetweenUsers(
        const std::string& userId1, const std::string& userId2) const;
    std::vector<PrivateMessage> getUserMessages(
        const std::string& userId) const;

    bool isInTeam(const std::string& userId, const std::string& teamId);
    bool isChannelInTeam(const std::string& channelId,
                         const std::string& teamId);

    std::vector<std::shared_ptr<User>> getUsersByTeam(
        const std::string& teamId);
    std::vector<std::shared_ptr<Team>> getUserTeams(const std::string& userId);

    bool addUser(const std::shared_ptr<User>& user);
    bool addTeam(const std::shared_ptr<Team>& team);
    bool addChannel(const std::shared_ptr<Channel>& channel);
    bool addThread(const std::shared_ptr<Thread>& thread);
    bool addReply(const std::string& replyId,
                  const std::shared_ptr<Reply>& reply);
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
    std::unordered_map<std::string, std::shared_ptr<User>> users;
    std::unordered_map<std::string, std::shared_ptr<Team>> teams;
    std::unordered_map<std::string, std::shared_ptr<Channel>> channels;
    std::unordered_map<std::string, std::shared_ptr<Thread>> threads;
    std::unordered_map<std::string, std::shared_ptr<Reply>> replies;
    std::vector<PrivateMessage> messages;
};
