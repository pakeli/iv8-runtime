#include "iv8/web_method.h"

#include <unordered_map>

namespace iv8 {

int web_method_length(std::string_view receiver, std::string_view name) {
    if (receiver == "PerformanceObserver") return 0;
    if (receiver == "PerformanceObserverEntryList") return name == "getEntries" ? 0 : 1;
    if (receiver == "StorageManager" || receiver == "storage_manager") return 0;
    if (receiver == "FileSystemHandle") return name == "isSameEntry" ? 1 : 0;
    if (receiver == "FileSystemDirectoryHandle") {
        return (name == "getDirectoryHandle" || name == "getFileHandle" ||
                name == "removeEntry" || name == "resolve") ? 1 : 0;
    }
    if (receiver == "FileSystemFileHandle") return name == "move" ? 1 : 0;
    if (receiver == "Crypto" || receiver == "crypto") {
        return name == "getRandomValues" ? 1 : 0;
    }
    if (receiver == "SubtleCrypto") {
        if (name == "unwrapKey") return 7;
        if (name == "decapsulateKey") return 6;
        if (name == "deriveKey" || name == "importKey" || name == "encapsulateKey") return 5;
        if (name == "verify" || name == "wrapKey") return 4;
        if (name == "decrypt" || name == "encrypt" || name == "generateKey" ||
            name == "sign" || name == "decapsulateBits") return 3;
        return 2;
    }
    if (receiver == "console") {
        return name == "context" ? 1 : 0;
    }
    if (receiver == "Subscriber" || receiver == "subscriber") {
        return (name == "addTeardown" || name == "error" || name == "next") ? 1 : 0;
    }
    if (receiver == "Observable" || receiver == "observable") {
        if (name == "catch" || name == "drop" || name == "every" ||
            name == "filter" || name == "finally" || name == "find" ||
            name == "flatMap" || name == "forEach" || name == "map" ||
            name == "reduce" || name == "some" || name == "switchMap" ||
            name == "take" || name == "takeUntil") {
            return 1;
        }
        return 0;
    }
    if (receiver == "EventCounts") {
        return (name == "forEach" || name == "get" || name == "has") ? 1 : 0;
    }
    if (receiver == "Performance" || receiver == "performance") {
        if (name == "mark" || name == "measure" ||
            name == "getEntriesByName" || name == "getEntriesByType" ||
            name == "setResourceTimingBufferSize") {
            return 1;
        }
        return 0;
    }
    if (receiver == "Scheduler" || receiver == "scheduler") {
        return name == "postTask" ? 1 : 0;
    }
    if (receiver == "TaskController") {
        return name == "setPriority" ? 1 : 0;
    }
    if (receiver == "XMLHttpRequest" || receiver == "xml_http_request") {
        if (name == "open" || name == "setRequestHeader") return 2;
        if (name == "getResponseHeader" || name == "overrideMimeType" ||
            name == "setAttributionReporting" || name == "setPrivateToken") return 1;
        return 0;
    }
    if ((receiver == "History" || receiver == "history") &&
        (name == "pushState" || name == "replaceState")) return 2;
    if ((receiver == "ScreenOrientation" || receiver == "orientation") &&
        name == "lock") return 1;
    if ((receiver == "Navigator" || receiver == "navigator") &&
        name == "vibrate") return 1;
    if ((receiver == "MediaKeyStatusMap" || receiver == "media_key_status_map") &&
        (name == "get" || name == "has" || name == "forEach")) return 1;
    if ((receiver == "KeyboardLayoutMap" || receiver == "keyboard_layout_map") &&
        (name == "get" || name == "has" || name == "forEach")) return 1;
    if ((receiver == "WGSLLanguageFeatures" || receiver == "wgsl_language_features") &&
        (name == "has" || name == "forEach")) return 1;
    if ((receiver == "HID" || receiver == "hid" ||
         receiver == "USB" || receiver == "usb") &&
        name == "requestDevice") return 1;
    if ((receiver == "MediaDevices" || receiver == "media_devices") &&
        name == "getUserMedia") return 0;
    if ((receiver == "ServiceWorkerRegistration" || receiver == "service_worker_registration") &&
        name == "update") return 0;
    if ((receiver == "StorageBucketManager" || receiver == "storage_buckets") &&
        (name == "open" || name == "delete")) return 1;
    if ((receiver == "LockManager" || receiver == "locks") &&
        name == "request") return 2;
    if ((receiver == "LockManager" || receiver == "locks") &&
        name == "query") return 0;
    if ((receiver == "CredentialsContainer" || receiver == "credentials") &&
        name == "get") return 0;
    if (name == "queryUsageAndQuota" || name == "requestQuota") return 1;
    if (name == "add" && receiver == "host_probe") return 2;
    if (name == "replace" && (receiver == "Location" || receiver == "location")) return 1;
    static const std::unordered_map<std::string_view, int> lengths = {
        {"fetch", 1}, {"echo", 1}, {"getElementById", 1}, {"querySelector", 1},
        {"querySelectorAll", 1}, {"getElementsByTagName", 1},
        {"getElementsByClassName", 1}, {"getElementsByName", 1},
        {"createElement", 1}, {"createTextNode", 1}, {"createComment", 1},
        {"appendChild", 1}, {"removeChild", 1}, {"insertBefore", 2},
        {"replaceChild", 2}, {"isEqualNode", 1}, {"isSameNode", 1},
        {"contains", 1}, {"getAttribute", 1}, {"hasAttribute", 1},
        {"setAttribute", 2}, {"removeAttribute", 1}, {"toggleAttribute", 1},
        {"matches", 1}, {"closest", 1}, {"insertAdjacentElement", 2},
        {"insertAdjacentHTML", 2}, {"insertAdjacentText", 2},
        {"addEventListener", 2}, {"removeEventListener", 2},
        {"dispatchEvent", 1}, {"addListener", 1}, {"removeListener", 1},
        {"assign", 1}, {"replace", 2}, {"getContext", 1},
        {"getItem", 1}, {"setItem", 2}, {"removeItem", 1}, {"key", 1},
        {"setTimeout", 1}, {"setInterval", 1}, {"requestAnimationFrame", 1},
        {"cancelAnimationFrame", 1}, {"requestIdleCallback", 1},
        {"cancelIdleCallback", 1}, {"queueMicrotask", 1}, {"postMessage", 1},
        {"atob", 1}, {"btoa", 1}, {"matchMedia", 1},
        {"setCustomValidity", 1}, {"item", 1}, {"namedItem", 1},
        {"toggle", 1}, {"observe", 2}, {"readAsText", 1},
        {"readAsArrayBuffer", 1}, {"query", 1}, {"getRandomValues", 1},
        {"getHighEntropyValues", 1},
        {"parseFromString", 2}, {"createElementNS", 2},
        {"createAttribute", 1}, {"createAttributeNS", 2}, {"getElementsByTagNameNS", 2},
        {"getAttributeNS", 2}, {"hasAttributeNS", 2}, {"setAttributeNS", 3},
        {"removeAttributeNS", 2}, {"getAttributeNode", 1}, {"getAttributeNodeNS", 2},
        {"setAttributeNode", 1}, {"setAttributeNodeNS", 1}, {"removeAttributeNode", 1},
        {"getNamedItem", 1}, {"getNamedItemNS", 2}, {"setNamedItem", 1},
        {"setNamedItemNS", 1}, {"removeNamedItem", 1}, {"removeNamedItemNS", 2},
        {"compareDocumentPosition", 1}, {"importNode", 1}, {"adoptNode", 1},
        {"moveTo", 2}, {"moveBy", 2},
        {"resizeTo", 2}, {"resizeBy", 2},
        {"registerProtocolHandler", 2}, {"unregisterProtocolHandler", 2},
        {"getUserMedia", 3}, {"webkitGetUserMedia", 3},
        {"requestMediaKeySystemAccess", 2}, {"setServerCertificate", 1},
        {"generateRequest", 2}, {"load", 1}, {"update", 1},
        {"clearWatch", 1}, {"getCurrentPosition", 1}, {"watchPosition", 1},
        {"write", 1}, {"writeText", 1}, {"getType", 1}, {"store", 1},
        {"setActionHandler", 2}, {"setCameraActive", 1},
        {"setMicrophoneActive", 1}, {"decodingInfo", 1}, {"encodingInfo", 1},
        {"isSessionSupported", 1}, {"requestSession", 1}, {"reconnect", 1},
        {"register", 1}, {"showNotification", 1}, {"setExpires", 1},
        {"setStatus", 1}, {"getManagedConfiguration", 1},
        {"updateInkTrailStartPoint", 2},
        {"when", 1}, {"forEach", 1},
    };
    const auto found = lengths.find(name);
    return found == lengths.end() ? 0 : found->second;
}

v8::MaybeLocal<v8::Function> make_web_method(
    v8::Isolate* isolate, v8::Local<v8::Context> context,
    std::string_view name, int length, v8::FunctionCallback callback,
    v8::Local<v8::Value> data) {
    v8::Local<v8::String> function_name;
    if (!v8::String::NewFromUtf8(isolate, name.data(),
            v8::NewStringType::kNormal, static_cast<int>(name.size()))
             .ToLocal(&function_name)) {
        return {};
    }
    v8::Local<v8::Function> function;
    if (!v8::Function::New(context, callback, data, length,
            v8::ConstructorBehavior::kThrow).ToLocal(&function)) {
        return {};
    }
    function->SetName(function_name);
    return function;
}

}  // namespace iv8
