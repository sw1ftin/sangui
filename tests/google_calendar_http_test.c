#define SANGUI_GOOGLE_HTTP_TEST 1
#include "../native/google_calendar_http.c"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

struct fake_curl {
 const char *url,*protocols,*form,*method;
 curl_off_t form_length;
 long follow,verify_peer,verify_host,timeout,connect_timeout,nosignal,post;
 curl_write_callback writer,header;
 void *write_data,*header_data;
 curl_xferinfo_callback progress;
 void *progress_data;
 struct curl_slist *headers;
};
static struct fake_curl fake;static int scenario,performs;
static CURL *fake_init(void){memset(&fake,0,sizeof fake);return (CURL*)&fake;}
static void fake_cleanup(CURL *c){assert(c==(CURL*)&fake);}
static CURLcode fake_setopt(CURL *c,CURLoption opt,...){
 assert(c==(CURL*)&fake);va_list v;va_start(v,opt);
 switch(opt){
 case CURLOPT_URL:fake.url=va_arg(v,const char*);break;
 case CURLOPT_PROTOCOLS_STR:fake.protocols=va_arg(v,const char*);break;
 case CURLOPT_FOLLOWLOCATION:fake.follow=va_arg(v,long);break;
 case CURLOPT_SSL_VERIFYPEER:fake.verify_peer=va_arg(v,long);break;
 case CURLOPT_SSL_VERIFYHOST:fake.verify_host=va_arg(v,long);break;
 case CURLOPT_TIMEOUT_MS:fake.timeout=va_arg(v,long);break;
 case CURLOPT_CONNECTTIMEOUT_MS:fake.connect_timeout=va_arg(v,long);break;
 case CURLOPT_NOSIGNAL:fake.nosignal=va_arg(v,long);break;
 case CURLOPT_POST:fake.post=va_arg(v,long);break;
 case CURLOPT_CUSTOMREQUEST:fake.method=va_arg(v,const char*);break;
 case CURLOPT_POSTFIELDS:fake.form=va_arg(v,const char*);break;
 case CURLOPT_POSTFIELDSIZE_LARGE:fake.form_length=va_arg(v,curl_off_t);break;
 case CURLOPT_WRITEFUNCTION:fake.writer=va_arg(v,curl_write_callback);break;
 case CURLOPT_WRITEDATA:fake.write_data=va_arg(v,void*);break;
 case CURLOPT_HEADERFUNCTION:fake.header=va_arg(v,curl_write_callback);break;
 case CURLOPT_HEADERDATA:fake.header_data=va_arg(v,void*);break;
 case CURLOPT_XFERINFOFUNCTION:fake.progress=va_arg(v,curl_xferinfo_callback);break;
 case CURLOPT_XFERINFODATA:fake.progress_data=va_arg(v,void*);break;
 case CURLOPT_HTTPHEADER:fake.headers=va_arg(v,struct curl_slist*);break;
 default:break;
 }
 va_end(v);return CURLE_OK;
}
static struct curl_slist *fake_append(struct curl_slist *head,const char *s){
 struct curl_slist *n=g_new0(struct curl_slist,1);n->data=g_strdup(s);
 if(!head)return n;struct curl_slist *p=head;while(p->next)p=p->next;p->next=n;return head;
}
static void fake_free(struct curl_slist *head){
 while(head){struct curl_slist *next=head->next;assert(!head->data[0]);g_free(head->data);g_free(head);head=next;}
}
static CURLcode fake_getinfo(CURL *c,CURLINFO info,...){
 assert(c==(CURL*)&fake&&info==CURLINFO_RESPONSE_CODE);va_list v;va_start(v,info);*va_arg(v,long*)=scenario==2?429:scenario==5?412:scenario==6?204:200;va_end(v);return CURLE_OK;
}
static CURLcode fake_perform(CURL *c){
 assert(c==(CURL*)&fake);performs++;
 assert(fake.url&&!strcmp(fake.protocols,"https"));
 if(scenario==3)assert(!strcmp(fake.url,"https://oauth2.googleapis.com/token"));
 else assert(g_str_has_prefix(fake.url,"https://www.googleapis.com/"));
 assert(fake.follow==0&&fake.verify_peer==1&&fake.verify_host==2&&fake.timeout==15000&&fake.connect_timeout==5000&&fake.nosignal==1&&fake.post==(scenario==3));
 gboolean auth=FALSE,etag=FALSE,json=FALSE;for(struct curl_slist *p=fake.headers;p;p=p->next){if(!strcmp(p->data,"Authorization: Bearer inert-fixture-token"))auth=TRUE;if(!strcmp(p->data,"If-Match: \"etag\""))etag=TRUE;if(!strcmp(p->data,"Content-Type: application/json"))json=TRUE;}
 if(scenario==5)assert(etag&&json&&fake.method&&!strcmp(fake.method,"PATCH")&&fake.form&&strstr(fake.form,"Meeting"));
 if(scenario==6)assert(etag&&!json&&fake.method&&!strcmp(fake.method,"DELETE")&&!fake.form);
 if(scenario==3)assert(!auth&&fake.form_length==20&&!memcmp(fake.form,"code=inert-fixture-x",20));
 else assert(auth);
 assert(fake.writer&&fake.write_data&&fake.header&&fake.header_data&&fake.progress&&fake.progress_data);
 if(scenario==4){g_cancellable_cancel(fake.progress_data);assert(fake.progress(fake.progress_data,0,0,0,0)==1);return CURLE_ABORTED_BY_CALLBACK;}
 if(scenario==1){assert(fake.writer("x",1,GOOGLE_HTTP_LIMIT+1,fake.write_data)==0);return CURLE_WRITE_ERROR;}
 if(scenario==2){char h[]="Retry-After: 9999\r\n";assert(fake.header(h,1,strlen(h),fake.header_data)==strlen(h));}
 if(scenario==6)return CURLE_OK;
 char body[]="{\"kind\":\"calendar#events\",\"items\":[]}";
 assert(fake.writer(body,1,strlen(body),fake.write_data)==strlen(body));
 return CURLE_OK;
}
int main(void){
 GoogleCurlApi api={.easy_init=fake_init,.easy_setopt=fake_setopt,.easy_perform=fake_perform,.easy_getinfo=fake_getinfo,.easy_cleanup=fake_cleanup,.slist_append=fake_append,.slist_free_all=fake_free};
 GoogleHttpResponse response={0};GCancellable *cancel=g_cancellable_new();
 char *url=google_calendar_events_url("fixture",NULL,NULL,NULL,NULL);
 assert(url&&google_http_run(&api,url,NULL,0,"inert-fixture-token",cancel,&response)==0);
 assert(response.status==200&&response.body&&response.body->len>0);google_http_response_clear(&response);
 scenario=1;assert(google_http_run(&api,url,NULL,0,"inert-fixture-token",cancel,&response)<0&&!response.body);
 scenario=2;assert(google_http_run(&api,url,NULL,0,"inert-fixture-token",cancel,&response)==0&&response.status==429&&response.retry_after==600);google_http_response_clear(&response);
 scenario=3;assert(google_http_run(&api,"https://oauth2.googleapis.com/token",(const uint8_t*)"code=inert-fixture-x",20,NULL,cancel,&response)==0);google_http_response_clear(&response);
 assert(!fixed_origin("http://www.googleapis.com/")&&!fixed_origin("https://googleapis.com.example/")&&!fixed_origin("https://user@www.googleapis.com/")&&!fixed_origin("https://www.googleapis.com:444/")&&!fixed_origin("https://www.googleapis.com/#fragment"));
 GoogleMutation mutation={.provider=1,.operation=2,.scopes=5,.kind=1,.fields=3,.enabled=TRUE,.confirmed=TRUE,.writable=TRUE,.source="fixture",.id="event",.revision="\"etag\"",.title="Meeting",.start="2026-12-28",.end="2026-12-29"};
 scenario=5;assert(!google_http_mutation_with(&api,&mutation,"inert-fixture-token",cancel,&response)&&response.status==412&&google_mutation_status(2,0,response.status)==2);google_http_response_clear(&response);
 mutation.operation=3;mutation.kind=0;mutation.fields=0;mutation.title[0]=mutation.start[0]=mutation.end[0]=0;
 scenario=6;assert(!google_http_mutation_with(&api,&mutation,"inert-fixture-token",cancel,&response)&&response.status==204);google_http_response_clear(&response);
 int before=performs;mutation.confirmed=FALSE;assert(google_http_mutation_with(&api,&mutation,"inert-fixture-token",cancel,&response)<0&&performs==before);
 assert(google_http_run(&api,url,NULL,0,"invalid\r\nheader",cancel,&response)<0&&performs==before);
 scenario=4;assert(google_http_run(&api,url,NULL,0,"inert-fixture-token",cancel,&response)<0&&performs==before+1&&!response.body);
 assert(google_http_run(&api,url,NULL,0,"inert-fixture-token",cancel,&response)<0&&performs==before+1);
 g_free(url);g_object_unref(cancel);
 puts("PASS: inert curl transport verifies TLS, forbids redirects, bounds response, handles cancel and wipes auth headers");
}
