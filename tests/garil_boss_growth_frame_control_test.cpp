#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
struct Image {
    unsigned base;
    std::vector<unsigned char> bytes;
    Image(const char* path,unsigned baseAddress):base(baseAddress) {
        std::ifstream f(path,std::ios::binary);
        bytes.assign(std::istreambuf_iterator<char>(f),{});
    }
    unsigned w(unsigned address) const {
        const auto i=address-base;
        return unsigned(bytes.at(i))*256+bytes.at(i+1);
    }
    unsigned l(unsigned address) const {return w(address)*65536u+w(address+2);}
};
int main(int argc,char** argv) {
    assert(argc==3);
    const Image battle(argv[1],0x06054000),main(argv[2],0x06006000);
    // Four morph call sites and the other victory-camera producer.
    assert(battle.l(0x06061040)==0x0604bca9 && battle.l(0x06061168)==0x0604bca9);
    assert(battle.w(0x06060f80)==0x2290 && battle.w(0x06060fc8)==0x2290);
    assert(battle.w(0x06061026)==0x2290 && battle.w(0x0606109a)==0x2390);
    assert(battle.l(0x06061a20)==0x0604bca9 && battle.w(0x060619a6)==0xe301 && battle.w(0x060619aa)==0x2230);
    assert(main.l(0x060061b0)==0x0604bca9 && main.w(0x060060fc)==0x2230);
    // Init stores the native background polygon pointer at graphics+0C.
    assert(main.l(0x06030a64)==0x0604bca4 && main.w(0x0603091e)==0x80b5);
    assert(main.w(0x060309aa)==0xe204 && main.w(0x060309c0)==0x1be3 && main.w(0x060309c2)==0x2e21);
    // Frame publication calls the TVMR gate before command/FBCR update.
    assert(main.l(0x06012fc8)==0x06030bf4 && main.l(0x06012fd8)==0x06030b38);
    assert(main.w(0x06012ebe)==0x430b && main.w(0x06012ed6)==0x430b);
    // If either +4 or +5 is set, do not issue the normal TVMR|8 write.
    assert(main.l(0x06030d28)==0x0604bca4 && main.l(0x06030d2c)==0x25d00000);
    assert(main.w(0x06030bf6)==0x8445 && main.w(0x06030bfa)==0x8444);
    assert(main.w(0x06030bfc)==0x230b && main.w(0x06030c00)==0x8b03);
    assert(main.w(0x06030c06)==0xcb08 && main.w(0x06030c08)==0x2301);
    // The same OR gate clears +5 and selects SKIP NEXT polygon (4004).
    assert(main.l(0x06030be0)==0x0604bca4 && main.w(0x06030bba)==0x4004);
    assert(main.w(0x06030b46)==0x8445 && main.w(0x06030b4a)==0x8444);
    assert(main.w(0x06030b4c)==0x230b && main.w(0x06030b50)==0x8d07);
    assert(main.w(0x06030b58)==0x8045 && main.w(0x06030b5c)==0x2321);
    assert(main.w(0x06030b62)==0xe304 && main.w(0x06030b66)==0x2131);
    // +4 separately suppresses one buffer swap; +5 alone does not.
    assert(main.w(0x06030b68)==0x8444 && main.w(0x06030b72)==0x8044);
    assert(main.l(0x06030bec)==0x25d00002 && main.w(0x06030b7a)==0x261a);
    assert(main.w(0x06030b7c)==0x2321 && main.w(0x06030b80)==0x8042);
}
