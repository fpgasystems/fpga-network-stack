/************************************************
Copyright (c) 2019, Systems Group, ETH Zurich.
All rights reserved.

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
this list of conditions and the following disclaimer in the documentation
and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors
may be used to endorse or promote products derived from this software
without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
************************************************/

// Unit test for NAKs in the requester's retransmitter. A NAK resends from the request that starts
// at its PSN to the tail of the QP's list. When no request starts there (an ACK released it, the
// PSN lies past the tail, or inside a multi-packet request), nothing is resent and the
// retransmitter must go on serving ACKs, NAKs, timer requests and inserts. The test drives the
// retransmitter alone and plays the rest of the stack.

/* Build and run from the repository root, with the Vitis HLS headers:
     mkdir -p build && sed -e 's/${DATA_WIDTH}/64/' -e 's/${ROCE_STACK_MAX_QPS}/256/' \
         -e 's/${PMTU_RDMA}/4096/' hls/rocev2/rocev2_config.hpp.in > build/rocev2_config.hpp
     g++ -std=c++14 -I$XILINX_HLS/include -Ihls -Ihls/ib_transport_protocol -Ibuild \
         hls/ib_transport_protocol/test_retrans_nak.cpp -o build/test_retrans_nak \
         && build/test_retrans_nak
*/

#include "retransmitter/retransmitter.hpp"

#include <cstdio>
#include <vector>

namespace
{

stream<retransUpdate> upd("upd");
stream<retransRdInit> rd_init("rd_init");
stream<retransmission> nak("nak");
stream<retransmission> timer_req("timer_req");
stream<retransEntry> ins("ins");
stream<retransEvent> events("events");

int failures = 0;

void run(int cycles)
{
    for (int i = 0; i < cycles; ++i)
        retransmitter<0>(upd, rd_init, nak, timer_req, ins, events);
}

void check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "ok:  " : "FAIL:", what);
    failures += ok ? 0 : 1;
}

// The PSNs resent since the last call, printed under the check that follows
std::vector<unsigned> resent()
{
    std::vector<unsigned> psns;
    while (!events.empty())
        psns.push_back(events.read().psn.to_uint());
    std::printf("       resent:");
    if (psns.empty())
        std::printf(" nothing");
    for (unsigned psn : psns)
        std::printf(" %u", psn);
    std::printf("\n");
    return psns;
}

bool is(const std::vector<unsigned>& psns, std::initializer_list<unsigned> expected)
{
    return psns == std::vector<unsigned>(expected);
}

void insert(ap_uint<16> qpn, unsigned psn, uint32_t len)
{
    ins.write(retransEntry(qpn, psn, RC_RDMA_WRITE_ONLY, 0x10000, 0x20000, len, 1, 0, 1));
    run(100);
}

// An ACK releases the head of the QP's list and hands rx_exh_fsm an init, which is dropped here
void ack(ap_uint<16> qpn, ap_uint<24> psn)
{
    upd.write(retransUpdate(qpn, psn, RC_ACK));
    run(100);
    while (!rd_init.empty())
        rd_init.read();
}

void send_nak(ap_uint<16> qpn, ap_uint<24> psn)
{
    nak.write(retransmission(qpn, psn));
    run(200);
}

} // namespace

int main()
{
    run(64); // fill the free list

    // A NAK inside the list resends from its PSN to the tail
    for (unsigned psn = 100; psn < 105; ++psn)
        insert(1, psn, 1024);
    send_nak(1, 102);
    check(is(resent(), {102, 103, 104}), "NAK 102 resends 102..104");

    // A NAK for a request an ACK has released: nothing to resend, and the retransmitter goes on
    for (unsigned psn = 200; psn < 205; ++psn)
        insert(2, psn, 1024);
    ack(2, 200);
    send_nak(2, 200);
    check(resent().empty(), "NAK 200 after ACK 200 resends nothing");
    send_nak(2, 203);
    check(is(resent(), {203, 204}), "then NAK 203 resends 203..204");

    // The same with the ACK queued behind the NAK: the retransmitter serves updates first
    for (unsigned psn = 300; psn < 305; ++psn)
        insert(3, psn, 1024);
    nak.write(retransmission(3, 300));
    upd.write(retransUpdate(3, 300, RC_ACK));
    run(300);
    while (!rd_init.empty())
        rd_init.read();
    check(resent().empty(), "NAK 300 overtaken by ACK 300 resends nothing");
    send_nak(3, 302);
    check(is(resent(), {302, 303, 304}), "then NAK 302 resends 302..304");

    // A NAK past the tail: nothing to resend
    insert(4, 400, 1024);
    insert(4, 401, 1024);
    send_nak(4, 405);
    check(resent().empty(), "NAK 405 past the tail resends nothing");
    send_nak(4, 401);
    check(is(resent(), {401}), "then NAK 401 resends 401");

    // A NAK inside a multi-packet WRITE (PSNs 500..502): no request starts there, so nothing is
    // resent; the transport timer then resends the QP's whole list
    insert(5, 500, 3 * PMTU);
    insert(5, 503, 1024);
    send_nak(5, 501);
    check(resent().empty(), "NAK 501 inside WRITE 500..502 resends nothing");
    timer_req.write(retransmission(5));
    run(200);
    check(is(resent(), {500, 503}), "then a timeout resends 500 and 503");

    // Inserts still go through after all of the above
    for (unsigned psn = 600; psn < 603; ++psn)
        insert(6, psn, 1024);
    send_nak(6, 601);
    check(is(resent(), {601, 602}), "a new QP: NAK 601 resends 601..602");

    std::printf(failures ? "%d FAILURE(S)\n" : "ALL PASSED\n", failures);
    return failures ? 1 : 0;
}
