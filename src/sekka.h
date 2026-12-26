// SPDX-FileCopyrightText: 2026 yuta <yusabo90002@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

// sekka.h - definitions of the Sekka engine and context classes
#ifndef SEKKA_H
#define SEKKA_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// notifications_public.h - the optional dependency interface to the notifications
// addon (D-105). The `INTERFACE_INCLUDE_DIRECTORIES` of
// `Fcitx5::Module::Notifications` (an INTERFACE library) points at the header
// directory of the notifications module itself
// (`.../include/Fcitx5/Module/fcitx-module/notifications`), so the long form
// `<fcitx-module/notifications/notifications_public.h>` does not resolve in this build
// (measured; Fcitx5ModuleNotificationsConfig.cmake). The short form is used.
#include <notifications_public.h>
#include <fcitx-utils/event.h>
#include <fcitx-utils/inputbuffer.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontextproperty.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/instance.h>
#include <fcitx/text.h>

#include "sekkaconfig.h"
#include "sekkadictpath.h"

// Forward declarations of the libsekka C ABI
//
// This file is hand-written. The cbindgen-generated header
// (`.sekka-prefix/include/sekka/sekka.h`) is neither referenced by the C++ side nor
// synchronized automatically, so whenever the C ABI changes this must be fixed by hand
// (02.1-RESEARCH.md Pitfall 1).
extern "C" {
struct SekkaContextFfi;
struct SekkaDictionaryFfi;

// The three kinds of dictionary load failure (D-64, the detection side of SC6). The
// values must match the SEKKA_DICT_* constants in libsekka/src/capi.rs (changing only
// one side would still compile against the old signature).
enum SekkaDictError {
    SEKKA_DICT_OK = 0,
    SEKKA_DICT_ERROR_INVALID_ARG = 1,
    SEKKA_DICT_ERROR_NOT_FOUND = 2,
    SEKKA_DICT_ERROR_UNREADABLE = 3,
    SEKKA_DICT_ERROR_CORRUPT = 4,
    SEKKA_DICT_ERROR_OTHER = 5,
};

SekkaContextFfi *sekka_context_new(void);
void sekka_context_free(SekkaContextFfi *ctx);
void sekka_context_reset(SekkaContextFfi *ctx);
int sekka_context_process_key_event(SekkaContextFfi *ctx, uint32_t keysym,
                                     uint32_t modifiers, int is_release);
int sekka_context_trigger(SekkaContextFfi *ctx);
// SandS and sticky shift (M010). Returns 1 when all three values were applied, 0 for
// a NULL context, on panic, or when `sticky_keysym` is not accepted (sticky shift is
// then disabled and the other two values still apply). Every call drops a held Space
// and a pending sticky key.
int sekka_context_set_key_options(SekkaContextFfi *ctx, int sands_enabled,
                                  uint32_t sticky_keysym, int space_is_trigger);
// Hint key (M012). 0 turns hints off; otherwise the keysym of the hint key, which must
// be printable ASCII from 0x21 to 0x7E other than a digit, a letter, `-`, `/` or `>`.
// Returns 1 when the value was applied (0 included), 0 for a NULL context, on panic, or
// when `hint_keysym` is not accepted (hints are then turned off). A hint key equal to
// the sticky shift key of `sekka_context_set_key_options` is not in effect, whichever is
// called last. Nothing else in the context changes.
int sekka_context_set_hint_key(SekkaContextFfi *ctx, uint32_t hint_keysym);
// Candidate selection keys (M013). `keys` is a NUL-terminated ASCII string of 1 to 10
// characters, each a lowercase letter (a-z) or a digit (0-9), with no repeats; its order
// is the label order and its length is the number of candidates on one page of the
// candidate window. Returns 1 when the value was applied, 0 for a NULL context, a NULL
// or rejected `keys`, or on panic (the previous keys are then kept). A new context
// starts with "asdfjkl". Nothing else in the context changes.
int sekka_context_set_selection_keys(SekkaContextFfi *ctx, const char *keys);
// Candidate selection keys with symbols. The same as `sekka_context_set_selection_keys`,
// except that each character may also be a printable ASCII symbol (0x21 to 0x7E other
// than a letter or a digit), such as `;` in "asdfjkl;". Uppercase letters, Space and
// non-ASCII bytes are rejected. While the candidate window is open a selection key that
// is not a letter is handled before the hint key, SandS and sticky shift.
int sekka_context_set_selection_keys_v2(SekkaContextFfi *ctx, const char *keys);
char *sekka_context_get_preedit(SekkaContextFfi *ctx);
int sekka_context_get_preedit_cursor_pos(SekkaContextFfi *ctx);
char *sekka_context_poll_output(SekkaContextFfi *ctx);
int sekka_context_get_candidate_count(SekkaContextFfi *ctx);
int sekka_context_get_candidates(SekkaContextFfi *ctx, char **candidates,
                                  int max_count, int offset);
void sekka_context_select_candidate(SekkaContextFfi *ctx, int index);
void sekka_context_confirm_candidate(SekkaContextFfi *ctx);
int sekka_context_get_candidate_index(SekkaContextFfi *ctx);
int sekka_context_take_forward_key(SekkaContextFfi *ctx);
// Word registration (Phase 10, D-170).
int sekka_context_is_registering(SekkaContextFfi *ctx);
char *sekka_context_get_registration_reading(SekkaContextFfi *ctx);
char *sekka_context_get_registration_prompt(SekkaContextFfi *ctx);
// Where the part of the word being typed or converted starts (#7): a UTF-8 byte
// offset into sekka_context_get_preedit, up to sekka_context_get_preedit_cursor_pos.
// -1 when not registering.
int sekka_context_get_registration_segment_start(SekkaContextFfi *ctx);
void sekka_context_finalize_for_reset(SekkaContextFfi *ctx);
// Real-time guide (Phase 16, GUIDE-01).
char *sekka_context_get_guide(SekkaContextFfi *ctx);
int sekka_context_guide_remaining_ms(SekkaContextFfi *ctx);
// The always-on real-time guide: shown whenever romaji is typed, without a window.
// sekka_context_live_guide_change_ms is the wait until it may change without a key
// (a consonant waiting for its vowel), 0 when it will not.
char *sekka_context_get_live_guide(SekkaContextFfi *ctx);
char *sekka_context_get_live_guide_text(SekkaContextFfi *ctx);
char *sekka_context_get_settled_guide(SekkaContextFfi *ctx);
char *sekka_context_get_settled_guide_text(SekkaContextFfi *ctx);
int sekka_context_live_guide_change_ms(SekkaContextFfi *ctx);
// Deleting a dictionary entry with Ctrl-X (#9): the line to show above the input, an
// empty string when there is none. Freed with sekka_free_string.
char *sekka_context_get_purge_prompt(SekkaContextFfi *ctx);
void sekka_free_candidate_list(char **candidates, int count);
void sekka_free_string(char *str);
const char *sekka_get_version(void);

SekkaDictionaryFfi *sekka_file_dict_new(const char *path,
                                         const char *encoding);
SekkaDictionaryFfi *sekka_file_dict_new_with_error(const char *path,
                                                    const char *encoding,
                                                    int *out_error);
SekkaDictionaryFfi *sekka_user_dict_new(const char *path,
                                         const char *encoding);
void sekka_free_dictionary(SekkaDictionaryFfi *dict);
void sekka_context_set_dictionaries(SekkaContextFfi *ctx,
                                     SekkaDictionaryFfi **dicts, int count);
int sekka_context_save_dictionaries(SekkaContextFfi *ctx);
int sekka_dictionary_save(SekkaDictionaryFfi *dict);

// The key entry point that decides the conversion trigger itself (M023). The trigger
// keys are `count` (keysym, modifiers) pairs flattened into `keys` (`keys[2*i]` is the
// keysym, `keys[2*i+1]` the modifiers), 0 to 16 pairs; libsekka normalizes them and
// works out whether an unmodified Space is one of them. `sekka_context_handle_key`
// returns 1 when the key was consumed; `sekka_context_query_key` answers what it would
// do without changing anything (0 pass, 1 eat, 2 commit and forward).
int sekka_context_set_trigger_keys(SekkaContextFfi *ctx, const uint32_t *keys,
                                   uintptr_t count);
int sekka_context_handle_key(SekkaContextFfi *ctx, uint32_t keysym, uint32_t modifiers,
                             int is_release);
int sekka_context_query_key(const SekkaContextFfi *ctx, uint32_t keysym,
                            uint32_t modifiers, int is_release);
// Maps a Windows key event to a keysym and modifiers (M023). Not called by fcitx5-sekka;
// declared so that this list covers the whole C ABI.
int sekka_keysym_from_windows_key(uint32_t vk, uint32_t scan_code, int extended,
                                  uint32_t ch, uint32_t ch_plain, uint32_t modifiers,
                                  uint32_t *out_keysym, uint32_t *out_modifiers);
// Maps an IBus key event (keyval, keycode, state) to a keysym, modifiers and release flag
// (M029). Not called by fcitx5-sekka; declared so that this list covers the whole C ABI.
int sekka_keysym_from_ibus_key(uint32_t keyval, uint32_t keycode, uint32_t state,
                               uint32_t *out_keysym, uint32_t *out_modifiers,
                               int *out_is_release);

// Values of `sekka_context_get_preedit_state` (M024). They must match the
// SEKKA_PREEDIT_* constants in libsekka/src/capi.rs.
enum SekkaPreeditState {
    SEKKA_PREEDIT_EMPTY = 0,
    SEKKA_PREEDIT_INPUT = 1,
    SEKKA_PREEDIT_CONVERTED = 2,
};

// Whether the preedit is empty, being typed or a conversion result (M024).
int sekka_context_get_preedit_state(SekkaContextFfi *ctx);
// The page of the candidate window (M024): the page holding the selected candidate,
// with as many candidates as there are selection keys. While the window is closed the
// page start and the current page are -1 and the counts are 0.
int sekka_context_get_page_start(SekkaContextFfi *ctx);
int sekka_context_get_page_candidate_count(SekkaContextFfi *ctx);
int sekka_context_get_page_count(SekkaContextFfi *ctx);
int sekka_context_get_current_page(SekkaContextFfi *ctx);
// The label of a position on the page ("a. " for position 0 with the default keys), or
// NULL out of range; freed with `sekka_free_string`.
char *sekka_context_get_page_label(SekkaContextFfi *ctx, int position);
// A page move from the UI (M024): selects the head of the next, previous or given page
// without committing anything. 1 when the page moved, 0 (nothing changes) otherwise.
int sekka_context_next_page(SekkaContextFfi *ctx);
int sekka_context_prev_page(SekkaContextFfi *ctx);
int sekka_context_select_page(SekkaContextFfi *ctx, int page);
// The key settings one by one (M024). `sekka_context_set_sands` changes SandS alone.
// The sticky shift key and the hint key are taken with their modifiers; a key with any
// modifier is not accepted and turns the feature off (the return value is then 0).
int sekka_context_set_sands(SekkaContextFfi *ctx, int enabled);
int sekka_context_set_sticky_key(SekkaContextFfi *ctx, uint32_t keysym,
                                 uint32_t modifiers);
int sekka_context_set_hint_key_with_modifiers(SekkaContextFfi *ctx, uint32_t keysym,
                                              uint32_t modifiers);
}

namespace fcitx {

/// Passes the configured candidate selection keys to `ctx` with
/// `sekka_context_set_selection_keys_v2`. When libsekka rejects them, the default
/// `kDefaultSelectionKeys` is passed instead and false is returned; true when the
/// configured keys were applied. libsekka alone decides which keys are accepted.
///
/// Pure and free of any fcitx instance on purpose, so ctest (`selection_keys_test.cpp`,
/// which cannot link `sekka.cpp`) calls this very function.
inline bool applySelectionKeys(SekkaContextFfi *ctx, const std::string &keys) {
    if (sekka_context_set_selection_keys_v2(ctx, keys.c_str()) == 1) {
        return true;
    }
    sekka_context_set_selection_keys_v2(ctx, kDefaultSelectionKeys);
    return false;
}

/// Whether libsekka accepts `keys` as the candidate selection keys, asked on a context
/// made only for the question
inline bool selectionKeysAccepted(const std::string &keys) {
    auto *ctx = sekka_context_new();
    if (!ctx) {
        return false;
    }
    const bool accepted = sekka_context_set_selection_keys_v2(ctx, keys.c_str()) == 1;
    sekka_context_free(ctx);
    return accepted;
}

/// Real-time guide: turns the string returned by `sekka_context_get_live_guide_text`
/// into the auxUp text that `SekkaState::updatePreedit()` shows.
///
/// Takes ownership of `guide` and frees it with `sekka_free_string` exactly once.
/// NULL or an empty string - libsekka shows nothing with nothing typed, in the
/// commit display, while reselecting or while registering - gives an empty `Text`,
/// and the caller then leaves auxUp as the panel reset left it. Otherwise one plain
/// segment, unchanged: what to show is decided in libsekka alone.
///
/// Pure and free of any fcitx instance or input context on purpose, so ctest
/// (`guide_test.cpp`, which cannot link `sekka.cpp`) calls this very function
/// (D-233). The text is never logged (D-102/D-105).
inline Text guideAuxUpText(char *guide) {
    Text text;
    if (guide) {
        if (guide[0] != '\0') {
            text.append(std::string(guide));
        }
        sekka_free_string(guide);
    }
    return text;
}

/// Deleting a dictionary entry with Ctrl-X (#9): turns the string returned by
/// `sekka_context_get_purge_prompt` into the auxUp text that
/// `SekkaState::updatePreedit()` shows instead of the guide.
///
/// The same rules as `guideAuxUpText`: takes ownership of `prompt` and frees it once,
/// NULL or an empty string gives an empty `Text`, otherwise one plain segment as
/// libsekka wrote it. Pure, so ctest calls it.
inline Text purgeAuxUpText(char *prompt) { return guideAuxUpText(prompt); }

/// The wait, in microseconds, of the one-shot timer that redraws the real-time guide,
/// from the value `sekka_context_live_guide_change_ms` returned; 0 means no timer,
/// because the guide will not change without a key. The product is taken
/// in `uint64_t`, so even `INT_MAX` cannot overflow. Pure and free of any fcitx
/// instance on purpose, so ctest pins it (D-233); `SekkaState::syncGuideTimer()`
/// (Phase 16, plan 03) is its caller.
inline uint64_t guideTimerDelayUsec(int remainingMs) {
    return remainingMs > 0 ? static_cast<uint64_t>(remainingMs) * 1000 : 0;
}

class SekkaEngine;

/// State of a Sekka input context
///
/// Inherits fcitx5's InputContextProperty and manages the Sekka conversion state of
/// each input context. It owns a libsekka SekkaContextFfi.
class SekkaState : public InputContextProperty {
public:
    explicit SekkaState(SekkaEngine *engine, InputContext &ic);
    ~SekkaState() override;

    /// Processes a key event
    void keyEvent(KeyEvent &event);

    /// Resets the context state. Only when `commitPending` is true does it commit the
    /// uncommitted text before clearing the state (D-14 / D-15)
    void reset(bool commitPending);

    /// Returns the libsekka context
    SekkaContextFfi *context() const { return ctx_; }

private:
    /// Updates the preedit display
    void updatePreedit();

    /// Updates the display while word registration is active (D-170,
    /// Phase 10). Sets the application's own input position (client
    /// preedit) to just the outermost step's reading, and the popup (auxUp +
    /// preedit) to the registration label/prompt and the word being
    /// assembled, together instead of the usual either/or split.
    void updateRegistrationPanel();

    /// Attaches the candidate window to the input panel when there are
    /// candidates to show (D-116). Factored out of `updatePreedit()` so
    /// `updateRegistrationPanel()` can reuse the same candidate-list wiring
    /// (the body and the callback lambda are unchanged either way).
    void attachCandidateList();

    /// Checks for committed output and sends it to the application
    void checkAndCommit();

    /// Arms, re-arms or drops the one-shot timer that redraws the real-time guide when
    /// it changes without a keystroke (a consonant waiting for its vowel, once the
    /// typing stops). The wait comes only from `sekka_context_live_guide_change_ms`,
    /// so the moment itself lives in libsekka alone.
    void syncGuideTimer();

    SekkaEngine *engine_;
    InputContext &ic_;
    SekkaContextFfi *ctx_;

    /// Whether the last `updatePreedit()` drew a guide that libsekka will change
    /// without a key (a consonant waiting for its vowel), so that one drawn just
    /// before its change is redrawn even when no timer is left for it.
    bool guideHeld_ = false;

    /// The one-shot guide timer, one per input context. It is dropped first in the
    /// destructor, because its callback captures `this`.
    std::unique_ptr<EventSourceTime> guideTimer_;
};

/// The Sekka input method engine
///
/// Inherits fcitx5's InputMethodEngineV2 and manages the lifecycle of the Sekka input
/// method.
class SekkaEngine : public InputMethodEngineV2 {
public:
    SekkaEngine(Instance *instance);
    ~SekkaEngine() override;

    /// Called when the input method is activated
    void activate(const InputMethodEntry &entry,
                  InputContextEvent &event) override;

    /// Called when the input method is deactivated
    void deactivate(const InputMethodEntry &entry,
                    InputContextEvent &event) override;

    /// Processes a key event
    void keyEvent(const InputMethodEntry &entry, KeyEvent &event) override;

    /// Resets the context state
    void reset(const InputMethodEntry &entry,
               InputContextEvent &event) override;

    /// Reloads the configuration
    void reloadConfig() override;

    /// Saves the addon's data (called on fcitx5 shutdown, on the idle save timer and on
    /// an explicit save request)
    void save() override;

    /// Returns the configuration object (used by `Controller1.GetConfig`, D-104).
    /// The default implementation of `AddonInstance` returns `nullptr`, so without this
    /// `GetConfig` fails with "Failed to get addon config.".
    const Configuration *getConfig() const override { return &config_; }

    /// Receives a configuration, saves it and then reloads it (used by
    /// `Controller1.SetConfig`, D-104). Implemented in `sekka.cpp`. No per-input-method
    /// configuration (a custom override of `getConfigForInputMethod`) is provided, since
    /// Sekka has only one input method.
    void setConfig(const RawConfig &config) override;

    /// Returns a reference to the configuration object
    const SekkaConfig &config() const { return config_; }

    /// Returns a reference to the fcitx5 instance
    Instance *instance() { return instance_; }

    /// Sets the loaded dictionaries on a context
    void applyDictionaries(SekkaContextFfi *ctx) const;

    /// Passes the trigger keys, SandS, sticky shift (M010), hint key (M012) and candidate
    /// selection key (M013) options of the configuration to a context. libsekka makes
    /// every decision (normalizing the keys, rejecting a key with modifiers, whether
    /// Space is a trigger key); this only copies the configured values to
    /// `sekka_context_set_trigger_keys`, `sekka_context_set_sands`,
    /// `sekka_context_set_sticky_key`, `sekka_context_set_hint_key_with_modifiers` and
    /// `sekka_context_set_selection_keys_v2` (`applySelectionKeys`, which falls back to
    /// `kDefaultSelectionKeys` for a rejected value).
    void applyKeyOptions(SekkaContextFfi *ctx) const;

private:
    /// Opens the dictionaries according to the configuration
    void openDictionaries();

    /// Frees the dictionary handles
    void closeDictionaries();

    /// Reopens the dictionaries and sets them again on every input context
    void reloadDictionaries();

    /// Notifies the user of a dictionary load failure (D-105 / FR-009). Single-notice
    /// version. Its body is a thin delegation to `notifyDictionaryErrors()` with a
    /// one-element batch (`{DictionaryErrorNotice{path, body}}`), so a single failure's
    /// dedup key is identical to the batch version's one-notice key
    /// (`dictionaryNoticeDedupKey`), and the user dictionary side (which never batches)
    /// keeps behaving exactly as before this plan.
    ///
    /// - a failure to notify must never stop input: it throws nothing and ignores the
    ///   return value (the "a failure does not stop input" discipline of D-105 / D-35 /
    ///   D-102)
    /// - the text never contains the user's input history: only the dictionary path and
    ///   the kind of failure (the discipline of sekka.cpp:262-264)
    /// - notifications is an optional dependency and notifications() can be null
    /// - deduplication is limited to "the same (path, body) pair as last time". The
    ///   caller passes the state of its own domain - master dictionary or user
    ///   dictionary - in `dedupSlot`, so the suppression is independent per domain
    ///   (05-REVIEW CR-01: with a single shared field, a success in one domain would wipe
    ///   out the suppression state of a failure in the other, turning into a bug where the
    ///   notification for the same failure is resent on every unrelated settings change).
    void notifyDictionaryError(std::string &dedupSlot, const std::string &path,
                                const std::string &body);

    /// Notifies the user of a batch of dictionary load problems from one
    /// `openDictionaries()` call (D-105 / FR-009 / 06-02 D-127). Used by the master
    /// dictionary domain, which can produce several notices in one call (one per skipped
    /// candidate, plus the D-127 "not found in the search locations" summary).
    ///
    /// - an empty `notices` batch clears `dedupSlot` and sends nothing: that domain's load
    ///   was clean this time, which is the same "success clears the slot" behavior as
    ///   05-REVIEW CR-01's per-domain clearing
    /// - the batch key (`dictionaryNoticeDedupKey(notices)`) is compared against
    ///   `dedupSlot`; an identical key sends nothing, so repeated
    ///   `reloadDictionaries()` calls with the same configuration do not pile up
    ///   notifications for the candidates that keep being skipped (06-CONTEXT.md
    ///   Claude's Discretion)
    /// - `notifications()` being null (the addon disabled or unavailable) means nothing is
    ///   sent and `dedupSlot` is left untouched, exactly like the single-notice version
    /// - each notice in the batch is sent through the same
    ///   `INotifications::sendNotification` call as before; only the body/path per notice
    ///   differs, so no other part of the notification (icon, timeout, actions) changes
    void notifyDictionaryErrors(std::string &dedupSlot,
                                const std::vector<DictionaryErrorNotice> &notices);

    /// Checks the configured candidate selection keys with libsekka and, when they are
    /// rejected, logs a warning and notifies the user that `kDefaultSelectionKeys` is used
    /// instead. Follows `notifyDictionaryErrors()`: a failure to notify never stops input,
    /// a null `notifications()` sends nothing and leaves the dedup state untouched, the
    /// same rejected value is notified only once in a row
    /// (`lastNotifiedSelectionKeys_`), and an accepted value clears that state.
    void checkSelectionKeys();

    Instance *instance_;
    SekkaConfig config_;
    FactoryFor<SekkaState> factory_;

    /// The master dictionary.
    SekkaDictionaryFfi *masterDict_ = nullptr;
    /// The user dictionary.
    SekkaDictionaryFfi *userDict_ = nullptr;
    /// Path of the user dictionary (the value openDictionaries() actually used; kept so
    /// the warning log of save() can say which file failed to save).
    std::string userDictPath_;

    /// Optional dependency loader for the notifications addon (D-105).
    /// `notifications()` is a member function returning `AddonInstance *` (which can be
    /// null); it expands into the two members `_notificationsFirstCall_` and
    /// `_notifications_`.
    FCITX_ADDON_DEPENDENCY_LOADER(notifications, instance_->addonManager());

    /// The key of the batch of notices last sent about the master dictionary
    /// (`dictionaryNoticeDedupKey`, 06-02). Used for deduplication (D-105). It is cleared
    /// whenever a load in openDictionaries() produces an empty batch (nothing to notify -
    /// everything was clean), so the same failure recurring after an intervening success
    /// counts as a new failure. Success or failure on the user dictionary side does not
    /// affect this field (05-REVIEW CR-01: independent suppression state per domain).
    std::string lastNotifiedMasterDictError_;

    /// The concatenated key of the (path, body) pair last notified about the user
    /// dictionary. Used for deduplication (D-105). It is cleared when the user dictionary
    /// load in openDictionaries() succeeds, so the same failure recurring after an
    /// intervening success counts as a new failure. Success or failure on the master
    /// dictionary side does not affect this field (05-REVIEW CR-01: independent suppression
    /// state per domain).
    std::string lastNotifiedUserDictError_;

    /// The rejected selection keys value last notified (`checkSelectionKeys`), or empty.
    /// Cleared when the configured value is accepted, so the same rejected value set again
    /// after a valid one is notified again.
    std::string lastNotifiedSelectionKeys_;

    /// Whether `lastNotifiedSelectionKeys_` holds a value (an empty string is itself a
    /// rejected value, so emptiness alone cannot tell).
    bool selectionKeysNotified_ = false;
};

/// The Sekka addon factory
class SekkaFactory : public AddonFactory {
public:
    AddonInstance *create(AddonManager *manager) override {
        return new SekkaEngine(manager->instance());
    }
};

} // namespace fcitx

#endif // SEKKA_H
