/* The YouTube layer's HTTP transport on the payload's own TLS client (src/http.c).
   Replaces upstream's libcurl backend, so the console build needs no PacBrew ports. */
#include "yt/http.hpp"
#include "yt/types.hpp"

#include <strings.h>

#include "http.h"

namespace yt::http
{

Response perform(const Request &request)
{
    Response out;
    std::string url = absolute_url(request.url);
    char host[256], path[3072];
    if (http_split_url(url.c_str(), host, path) != 0) {
        out.error = "bad url";
        return out;
    }
    std::string headers;
    for (const Header &h : request.headers) {
        if (!strcasecmp(h.name.c_str(), "host") || !strcasecmp(h.name.c_str(), "content-length"))
            continue;
        headers += h.name;
        headers += ": ";
        headers += h.value;
        headers += "\r\n";
    }
    size_t limit = request.max_bytes ? request.max_bytes : (8u << 20);
    http_reply reply;
    if (http_request_ex(request.method.c_str(), host, path, headers.empty() ? nullptr : headers.c_str(),
                        request.body.empty() ? nullptr : request.body.data(), request.body.size(), limit, 1,
                        &reply) != 0) {
        out.error = "transport";
        return out;
    }
    out.status = reply.status;
    out.body.assign(reply.body ? reply.body : "", reply.len);
    http_reply_free(&reply);
    return out;
}

} // namespace yt::http
