#pragma once
#include <esp_http_client.h>
#include "ca.h"
// One bounded transfer per direction. Only a zero-filled synthetic payload is sent.
int measure(bool up){
  const int bytes=up?500000:1000000;
  esp_http_client_config_t cfg={};
  cfg.url=up?"https://speed.cloudflare.com/__up":"https://speed.cloudflare.com/__down?bytes=1000000";
  cfg.method=up?HTTP_METHOD_POST:HTTP_METHOD_GET;
  cfg.cert_pem=ca_list;cfg.timeout_ms=6500;cfg.buffer_size=4096;
  cfg.disable_auto_redirect=true;
  auto client=esp_http_client_init(&cfg);if(!client)return -1;
  esp_http_client_set_header(client,"Accept-Encoding","identity");
  esp_http_client_set_header(client,"Cache-Control","no-store");
  if(up)esp_http_client_set_header(client,"Content-Type","application/octet-stream");
  static char buf[4096];memset(buf,0,sizeof buf);
  int n=0,speed=-1;
  if(esp_http_client_open(client,up?bytes:0)==ESP_OK){
    uint32_t start=millis();
    auto headers=[&](){
      if(esp_http_client_fetch_headers(client)<0)return false;
      int status=esp_http_client_get_status_code(client);
      return status>=200&&status<300;
    };
    bool ok=up||headers();
    while(ok&&!app.cancel&&n<bytes&&millis()-start<30000){
      int chunk=bytes-n>4096?4096:bytes-n;
      int got=up?esp_http_client_write(client,buf,chunk):esp_http_client_read(client,buf,chunk);
      if(got<=0)break;
      n+=got;app.progress=(up?65:10)+n*(up?35:55)/bytes;
    }
    if(n==bytes&&!app.cancel&&(!up||headers())){
      uint32_t elapsed=millis()-start;
      if(elapsed)speed=(int)((800LL*n)/(1000LL*elapsed));
    }
    esp_http_client_close(client);
  }
  esp_http_client_cleanup(client);return speed;
}
void internetTask(void*){
  app.phase=1;app.progress=3;
  WiFi.begin(app.net,app.key);
  uint32_t start=millis();
  while(!app.cancel&&WiFi.status()!=WL_CONNECTED&&millis()-start<18000)delay(100);
  int result=6;
  if(!app.cancel&&WiFi.status()==WL_CONNECTED){
    app.phase=2;app.progress=7;
    configTime(0,0,"time.cloudflare.com","pool.ntp.org");
    start=millis();
    while(!app.cancel&&time(nullptr)<1735689600&&millis()-start<12000)delay(100);
    result=7;
    if(!app.cancel&&time(nullptr)>=1735689600){
      app.phase=3;app.down=measure(false);
      if(!app.cancel){app.phase=4;app.up=measure(true);}
      result=app.down<0?8:app.up<0?9:5;
    }
  }
  WiFi.disconnect(false,true);app.phase=app.cancel?10:result;app.running=false;
  vTaskDelete(nullptr);
}
