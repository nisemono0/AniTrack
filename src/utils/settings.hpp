#pragma once

#include "app/app.hpp"

#include <QString>


// Wrappers around App::instance()->settings()
namespace Settings {
// Template that returns a type T setting or default_value if key does not exist
// If the type T is an enum, it will static_cast the value to said enum type
template<typename T>
inline T get(const QString &key, const T &default_value) {
    return App::instance()->settings()->get(key, default_value);
}

// Template that sets key setting to T type value
// Value is set using QVariant::fromValue()
template<typename T>
inline void set(const QString &key, const T &value) {
    App::instance()->settings()->set(key, value);
}

// Save stored settings to disk
// Save enum types as their underlying int value
void syncToDisk();

// Signal that settings have changed
void signalChanges();

} // namespace Settings

