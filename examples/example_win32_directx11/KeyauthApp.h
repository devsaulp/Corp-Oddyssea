using namespace KeyAuth;

std::string name = XorStr("Devpinedo00's Application").c_str();
std::string ownerid = XorStr("PQA0aVbJj4").c_str();
std::string secret = XorStr("c8958fc344b784aafa2ef1342d43c71640e148a6d2f5204e8d560cdfaaea5672").c_str();
std::string version = XorStr("1.0").c_str();
std::string url = XorStr("https://keyauth.win/api/1.2/").c_str();

api KeyAuthApp(name, ownerid, secret, version, url);