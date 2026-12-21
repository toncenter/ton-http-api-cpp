import pytest
from tests.helpers import binary, block_id, error, success


@pytest.mark.live
@pytest.mark.parametrize("params", [{}, {"mode": 0}, {"mode": 1}], ids=["default", "latest", "shard-client"])
def test_masterchain_info_ext(api_method_call, params):
    result = success(api_method_call("getMasterchainInfoExt", **params))
    assert result["@type"] == "blocks.masterchainInfoExt"
    assert result["mode"] == params.get("mode", 0)
    assert isinstance(result["version"], int)
    assert isinstance(result["capabilities"], str)
    assert -(2**63) <= int(result["capabilities"]) < 2**63
    assert isinstance(result["last_utime"], int) and result["last_utime"] > 0
    assert isinstance(result["now"], int) and result["now"] > 0
    block_id(result["last"])
    assert result["last"]["workchain"] == -1
    binary(result["state_root_hash"], 32)
    init = result["init"]
    assert init["@type"] == "ton.blockIdExt"
    assert init["workchain"] == -1 and init["seqno"] == 0
    binary(init["root_hash"], 32)
    binary(init["file_hash"], 32)


@pytest.mark.validation
@pytest.mark.parametrize("mode", [-1, 2, 2**32, "invalid", ""])
def test_masterchain_info_ext_invalid_mode(api_method_call, mode):
    error(api_method_call("getMasterchainInfoExt", mode=mode))
