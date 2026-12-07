#include <Arduino.h>
#include <Preferences.h>
#include "mbedtls/pk.h"
#include "mbedtls/entropy.h"
#include "mbedtls/ctr_drbg.h"

Preferences prefs;

/* ========= Get Base MAC ========= */
String getBaseMAC() {
  uint64_t mac = ESP.getEfuseMac();
  char id[13];
  sprintf(id, "%04X%08X",
          (uint16_t)(mac >> 32),
          (uint32_t)mac);
  return String(id);
}

/* ========= Print Keys From NVS ========= */
void printKeysFromNVS() {

  prefs.begin("device", true);

  String pub  = prefs.getString("pub_key", "");
  String priv = prefs.getString("priv_key", "");

  prefs.end();

  if (pub.length() == 0 || priv.length() == 0) {
    Serial.println("[ERROR] Keys not found in NVS");
    return;
  }

  Serial.println("\n========= STORED KEYS =========");

  Serial.println("\n🔓 PUBLIC KEY:");
  Serial.println(pub);

  Serial.println("\n🔐 PRIVATE KEY:");
  Serial.println(priv);

  Serial.println("\n================================");
}

/* ========= Generate + Store Keys ========= */
bool generateAndStoreKeys(String hw_id) {

  Serial.println("[KEYGEN] Starting minimal ECC generation");

  mbedtls_pk_context pk;
  mbedtls_entropy_context entropy;
  mbedtls_ctr_drbg_context ctr_drbg;

  mbedtls_pk_init(&pk);
  mbedtls_entropy_init(&entropy);
  mbedtls_ctr_drbg_init(&ctr_drbg);

  String pers = "esp-" + hw_id;

  int ret = mbedtls_ctr_drbg_seed(
    &ctr_drbg,
    mbedtls_entropy_func,
    &entropy,
    (const unsigned char*)pers.c_str(),
    pers.length()
  );

  if (ret != 0) {
    Serial.println("[ERROR] RNG seed failed");
    goto cleanup;
  }

  ret = mbedtls_pk_setup(
    &pk,
    mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY)
  );

  if (ret != 0) {
    Serial.println("[ERROR] PK setup failed");
    goto cleanup;
  }

  ret = mbedtls_ecp_gen_key(
    MBEDTLS_ECP_DP_SECP256R1,
    mbedtls_pk_ec(pk),
    mbedtls_ctr_drbg_random,
    &ctr_drbg
  );

  if (ret != 0) {
    Serial.println("[ERROR] ECC key generation failed");
    goto cleanup;
  }

  char pub_buf[400];
  char priv_buf[800];

  ret = mbedtls_pk_write_pubkey_pem(&pk, (uint8_t*)pub_buf, sizeof(pub_buf));
  if (ret != 0) {
    Serial.println("[ERROR] Public key export failed");
    goto cleanup;
  }

  ret = mbedtls_pk_write_key_pem(&pk, (uint8_t*)priv_buf, sizeof(priv_buf));
  if (ret != 0) {
    Serial.println("[ERROR] Private key export failed");
    goto cleanup;
  }

  prefs.begin("device", false);
  prefs.putString("pub_key", pub_buf);
  prefs.putString("priv_key", priv_buf);
  prefs.putBool("provisioned", true);
  prefs.end();

  Serial.println("[SUCCESS] Keys generated and stored");
  Serial.print("[INFO] Free heap after store: ");
  Serial.println(ESP.getFreeHeap());

cleanup:
  mbedtls_pk_free(&pk);
  mbedtls_entropy_free(&entropy);
  mbedtls_ctr_drbg_free(&ctr_drbg);

  return (ret == 0);
}

/* ========= Check Provisioned ========= */
bool isProvisioned() {
  prefs.begin("device", true);
  bool prov = prefs.getBool("provisioned", false);
  prefs.end();
  return prov;
}

/* ========= Setup ========= */
void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println("\n[BOOT] Minimal Secure Identity Init");

  String hw_id = getBaseMAC();
  Serial.print("[HW_ID] ");
  Serial.println(hw_id);

  Serial.print("[INFO] Free heap at start: ");
  Serial.println(ESP.getFreeHeap());

  if (!isProvisioned()) {
    Serial.println("[STATE] First boot → generating keys");

    if (!generateAndStoreKeys(hw_id)) {
      Serial.println("[FATAL] Key generation failed");
      return;
    }
  } else {
    Serial.println("[STATE] Already provisioned → skipping generation");
  }

  printKeysFromNVS();

  Serial.println("[BOOT] Identity Ready");
}

/* ========= Loop ========= */
void loop() {
}
