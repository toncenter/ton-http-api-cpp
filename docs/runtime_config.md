# Implementing the TON HTTP API runtime config service

The standalone config service publishes two settings for `ton-http-api-cpp`. It owns the broadcast flag and the address blacklist. Each API instance polls the service and applies both settings as one snapshot.

## HTTP contract

Expose `POST /configs/values`. The API uses the exact URL configured in `runtime-config.dynamic_config_url`, so a different path also works when included in that URL. The API polls as soon as its components load and then every five seconds. Its HTTP timeout is two seconds.

Parse the request body as JSON regardless of the request's `Content-Type`. The client sends the service name and both requested keys. Treat `ids` as a set.

```json
{
  "service": "ton-http-api",
  "ids": ["TON_SEND_BOC_DISABLED", "TON_ADDRESS_BLACKLIST"]
}
```

Return HTTP 200 with `Content-Type: application/json` and both keys under `configs`. Include `updated_at` as a string. An RFC 3339 timestamp in UTC is suitable. Serve a complete snapshot on every successful poll, including when the values match the previous poll.

```json
{
  "updated_at": "2026-12-09T07:00:00Z",
  "configs": {
    "TON_SEND_BOC_DISABLED": true,
    "TON_ADDRESS_BLACKLIST": [
      "0:0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
    ]
  }
}
```

| Key | JSON type | API default | Meaning |
| --- | --- | --- | --- |
| `TON_SEND_BOC_DISABLED` | Boolean | `false` | `true` suppresses all three `sendBoc` methods. A static `sendboc_disabled: true` also suppresses broadcasts, even when the feed sends `false`. |
| `TON_ADDRESS_BLACKLIST` | Array of strings | `[]` | Replaces the entire transaction history blacklist. Publish `[]` to clear it. |

The API accepts raw TON addresses in `workchain:account-id` form and friendly TON addresses. Use a TON address parser when validating changes. The API compares the workchain and the 32-byte account ID, so equivalent encodings match and the same account ID in different workchains stays distinct. An invalid address, missing key, or wrong JSON type rejects the whole snapshot.

## Reference implementation

A file-backed server can use the response object above as its stored format. A database or existing configuration store can expose the same contract.

1. Seed the store with both keys and their defaults. On startup, read and validate the complete snapshot before making it available to HTTP handlers.
2. When an operator changes either setting, construct the next complete snapshot and validate both keys and every address. Record the update time. For a file-backed store, write a temporary file beside the current file and atomically rename it into place. Swap the active snapshot only after the write succeeds.
3. Have the POST handler parse the request and return the current snapshot from a single read. A small dedicated endpoint can return HTTP 400 for malformed JSON or an unsupported service or key set. Return HTTP 503 when the server has no valid snapshot to serve.
4. If a reload encounters bad data, keep serving the previous valid snapshot and report the reload failure. When running several config server replicas, have them serve the same published state.

## Connect the API

With the shipped static config, set this value in the API's config-vars file. For the systemd playbook, put the same option under `config_vars` in the Ansible variables.

```yaml
dynamic_config_url: https://config.example.org/configs/values
dynamic_config_cache_path: ./runtime-config/config.json
```

Each API instance saves a valid snapshot before applying it. If a poll or cache write fails, the instance keeps its current settings. On restart with the same URL, it restores the last valid saved snapshot when available. A fresh instance starts with defaults while polling in the background. Omitting the URL selects defaults and skips polling and cache recovery. See the [API configuration guide](dynamic-config.md) for the cache path and response behavior.

## Verify the implementation

Call the feed directly and verify that it returns both keys with the expected types. This request deliberately sends JSON with the form content type that a generic HTTP client may use.

```sh
curl --fail-with-body -sS \
  -X POST 'http://127.0.0.1:8080/configs/values' \
  -H 'Content-Type: application/x-www-form-urlencoded' \
  --data-binary '{"service":"ton-http-api","ids":["TON_SEND_BOC_DISABLED","TON_ADDRESS_BLACKLIST"]}'
```

- Publish `TON_SEND_BOC_DISABLED: true` and a sample blacklisted account. After a successful poll, verify that `sendBoc`, `sendBocReturnHash`, and `sendBocReturnHashNoError` return their existing disabled responses. The hash-returning methods return zero hashes. Verify that the blocked account receives empty history from `getTransactions` and `getTransactionsStd`.
- Publish `TON_SEND_BOC_DISABLED: false` and an empty blacklist. Verify that the API resumes its normal broadcast and transaction history behavior when static settings permit it.
- In a test environment, return HTTP 503 or an invalid snapshot and verify that the API keeps the previous valid settings. Restart the API with the feed offline and verify that it restores its saved snapshot from the same URL.

The polling and validation code lives in [RuntimeConfig](../ton-http-api/src/components/RuntimeConfig.cpp) and the pinned [userver HTTP config client](../external/userver/core/src/clients/config/client.cpp).

