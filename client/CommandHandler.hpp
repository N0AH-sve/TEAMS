/*
** EPITECH PROJECT, 2026
** MyTeams
** File description:
** CommandHandler
*/

#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "Context.hpp"

namespace client {

// Tailles max définies dans le sujet
inline constexpr std::size_t MAX_NAME_LENGTH = 32;
inline constexpr std::size_t MAX_DESCRIPTION_LENGTH = 255;
inline constexpr std::size_t MAX_BODY_LENGTH = 512;
inline constexpr std::size_t UUID_LENGTH = 36;

struct ParseResult {
    bool ok = false;
    std::string error = {};              // message d'erreur si !ok
    std::string command = {};            // "/login", "/send", …
    std::vector<std::string> args = {};  // arguments déjà dé-quotés
};

// ─────────────────────────────────────────────────────────────
//  Parser
//  • Chaque argument DOIT être entouré de doubles quotes → erreur sinon
//  • Vérifie les longueurs max selon le type attendu
// ─────────────────────────────────────────────────────────────
class CommandParser {
  public:
    // Extrait la commande et ses arguments depuis une ligne brute.
    // Retourne ParseResult::ok == false si une quote est manquante.
    static ParseResult parse(const std::string& line);

  private:
    // Extrait un token entre doubles quotes à partir de pos.
    // Avance pos après la quote fermante. Retourne nullopt si mal formé.
    static std::optional<std::string> extractQuoted(const std::string& line,
                                                    std::size_t& pos);
};

// ─────────────────────────────────────────────────────────────
//  Signature des handlers : reçoivent les args déjà parsés
//  et le contexte courant (en lecture/écriture pour /use)
// ─────────────────────────────────────────────────────────────
using CommandArgs = std::vector<std::string>;
using CommandHandler = std::function<void(const CommandArgs&, Context&)>;

// ─────────────────────────────────────────────────────────────
//  Dispatcher
//  Construit deux maps :
//    _fixedHandlers  → commandes dont le comportement ne dépend pas du contexte
//    _contextHandlers→ commandes /create, /list, /info (dépendent du contexte)
// ─────────────────────────────────────────────────────────────
class CommandDispatcher {
  public:
    CommandDispatcher();

    // Tente de dispatcher la commande parsée.
    // Retourne false si la commande est inconnue ou les args invalides.
    bool dispatch(const ParseResult& parsed, Context& ctx);

  private:
    // ── Validation ──────────────────────────────────────────
    // Vérifie le nombre d'args ET les longueurs max.
    // maxLengths[i] == 0 → pas de vérification de longueur pour cet arg.
    bool _validateArgs(const CommandArgs& args, std::size_t expectedCount,
                       const std::vector<std::size_t>& maxLengths,
                       const std::string& usage) const;

    // ── Helpers contexte ────────────────────────────────────
    bool _hasTeam(const Context& ctx) const;
    bool _hasChannel(const Context& ctx) const;
    bool _hasThread(const Context& ctx) const;

    // ── Handlers fixes ──────────────────────────────────────
    void _help(const CommandArgs&, Context&);
    void _login(const CommandArgs&, Context&);
    void _logout(const CommandArgs&, Context&);
    void _users(const CommandArgs&, Context&);
    void _user(const CommandArgs&, Context&);
    void _send(const CommandArgs&, Context&);
    void _messages(const CommandArgs&, Context&);
    void _subscribe(const CommandArgs&, Context&);
    void _subscribed(const CommandArgs&, Context&);
    void _unsubscribe(const CommandArgs&, Context&);
    void _use(const CommandArgs&, Context&);

    // ── Handlers contextuels ────────────────────────────────
    void _create(const CommandArgs&, Context&);
    void _list(const CommandArgs&, Context&);
    void _info(const CommandArgs&, Context&);

    // ── Maps ────────────────────────────────────────────────
    std::map<std::string, CommandHandler> _handlers;
};

}  // namespace client
