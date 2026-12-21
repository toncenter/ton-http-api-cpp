#pragma once
#include "handlers/TonlibRequestHandler.h"

namespace ton_http::handlers {

class GetMasterchainInfoExtHandler
    : public TonlibRequestHandler<schemas::v2::MasterchainInfoExtRequest, schemas::v2::MasterchainInfoExt> {
public:
  static constexpr std::string_view kName = "handler-GetMasterchainInfoExt";

  using TonlibRequestHandler::TonlibRequestHandler;

  schemas::v2::MasterchainInfoExtRequest ParseTonlibGetRequest(
    const HttpRequest& request, RequestContext& context
  ) const override;
  td::Status ValidateRequest(const schemas::v2::MasterchainInfoExtRequest& request) const override;
  td::Result<schemas::v2::MasterchainInfoExt> HandleRequestTonlibThrow(
    schemas::v2::MasterchainInfoExtRequest& request, multiclient::SessionPtr& session
  ) const override;
};

}  // namespace ton_http::handlers
