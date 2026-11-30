#include "Logging.h"
#include <winrt/Windows.Data.Json.h>
#include <stdexcept>

std::string TextFormatter::format(const LogEvent& event) const {
    std::ostringstream out;
    out << '[' << event.timestamp << "] [" << event.level << "] [" << event.source << "] " << event.message;
    return out.str();
}

std::string JsonFormatter::format(const LogEvent& event) const {
    using namespace winrt::Windows::Data::Json;
    JsonObject object;
    object.SetNamedValue(L"timestamp", JsonValue::CreateStringValue(winrt::to_hstring(event.timestamp)));
    object.SetNamedValue(L"level", JsonValue::CreateStringValue(winrt::to_hstring(event.level)));
    object.SetNamedValue(L"source", JsonValue::CreateStringValue(winrt::to_hstring(event.source)));
    object.SetNamedValue(L"message", JsonValue::CreateStringValue(winrt::to_hstring(event.message)));
    std::ostringstream out;
    out << winrt::to_string(object.Stringify());
    return out.str();
}

static std::string csvField(const std::string& value) {
    std::ostringstream out;
    const bool quoted = value.find('"') != std::string::npos;
    if (quoted) out << '"';
    for (char c : value) {
        if (c == ';' || c == '\r' || c == '\n') out << ' ';
        else if (c == '"') out << "\"\"";
        else out << c;
    }
    if (quoted) out << '"';
    return out.str();
}

std::string CsvFormatter::format(const LogEvent& event) const {
    std::ostringstream out;
    out << csvField(event.timestamp) << ';' << csvField(event.level) << ';'
        << csvField(event.source) << ';' << csvField(event.message);
    return out.str();
}

std::shared_ptr<ILogFormatter> createFormatter(const std::string& type) {
    if (type == "text") return std::make_shared<TextFormatter>();
    if (type == "json") return std::make_shared<JsonFormatter>();
    if (type == "csv") return std::make_shared<CsvFormatter>();
    throw std::invalid_argument("Неизвестный формат журнала: " + type);
}
