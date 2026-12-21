#include "GetMasterchainInfoExtHandler.h"

#include <boost/lexical_cast.hpp>

#include "converters/blocks.hpp"

namespace ton_http::handlers {

schemas::v2::MasterchainInfoExtRequest GetMasterchainInfoExtHandler::ParseTonlibGetRequest(
  const HttpRequest& request, RequestContext&
) const {
  schemas::v2::MasterchainInfoExtRequest req;
  if (request.HasArg("mode")) {
    try {
      req.mode = boost::lexical_cast<std::int32_t>(request.GetArg("mode"));
    } catch (const boost::bad_lexical_cast&) {
      throw utils::TonlibException("failed to parse mode", 422);
    }
  }
  return req;
}

td::Status GetMasterchainInfoExtHandler::ValidateRequest(const schemas::v2::MasterchainInfoExtRequest& request) const {
  if (request.mode != 0 && request.mode != 1) {
    return td::Status::Error(422, "mode must be 0 or 1");
  }
  return td::Status::OK();
}

td::Result<schemas::v2::MasterchainInfoExt> GetMasterchainInfoExtHandler::HandleRequestTonlibThrow(
  schemas::v2::MasterchainInfoExtRequest& request, multiclient::SessionPtr& session
) const {
  TRY_RESULT(result, tonlib_component_.DoRequest(&core::TonlibWorker::getMasterchainInfoExt, request.mode, session));
  return converters::Convert(result);
}

}  // namespace ton_http::handlers
