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
#pragma once

#include "../../axi_utils.hpp"
#include "../ib_transport_protocol.hpp"
using namespace hls;

const uint32_t META_TABLE_SIZE = 2000;

struct retransEvent;

struct retransUpdate
{
	ap_uint<16> qpn;
	ap_uint<24> latest_acked_req; //TODO rename?
    ibOpCode op_code;
	retransUpdate() {}
	retransUpdate(ap_uint<16> qpn, ap_uint<24> psn, ibOpCode op_code)
		:qpn(qpn), latest_acked_req(psn), op_code(op_code) {}
};

struct retransRdInit
{
    ap_uint<64> laddr;
    ap_uint<1>  lst;
    ap_uint<1>  host;
    retransRdInit() {}
    retransRdInit(ap_uint<64> laddr, ap_uint<1> lst, ap_uint<1> host)
        :laddr(laddr), lst(lst), host(host) {}
};

struct retransmission
{
	ap_uint<16> qpn;
	ap_uint<24> psn;
	bool		giveUp; // release all requests of the QP instead of retransmitting them
	//bool		implicit; //TODO or remove
	retransmission() {}
	retransmission(ap_uint<16> qpn)
		:qpn(qpn), psn(0), giveUp(false) {}
	retransmission(ap_uint<16> qpn, ap_uint<24> psn, bool giveUp = false)
		:qpn(qpn), psn(psn), giveUp(giveUp) {}
};

struct retransMeta
{
	ap_uint<16> qpn;
	ap_uint<24> psn;
	ibOpCode	opCode;
	retransMeta() {}
	retransMeta(ap_uint<16> qpn, ap_uint<24> psn, ibOpCode op)
		:qpn(qpn), psn(psn), opCode(op){}
};

struct retransAddrLen
{
	ap_uint<64> localAddr;
	ap_uint<64> remoteAddr;
	ap_uint<32> length;
    ap_uint<1>  lst;
    ap_uint<8>  offs;
    ap_uint<1>  host;
	retransAddrLen() {}
	retransAddrLen(ap_uint<64> laddr, ap_uint<64> raddr, ap_uint<32> len, ap_uint<1> lst, ap_uint<8> offs, ap_uint<1> host)
		:localAddr(laddr), remoteAddr(raddr), length(len), lst(lst), offs(offs), host(host) {}
};

struct retransEntry
{
	ap_uint<16> qpn;
	ap_uint<24> psn;
	ibOpCode	opCode;
	ap_uint<64> localAddr;
	ap_uint<64> remoteAddr;
	ap_uint<32> length;
    ap_uint<1>  lst;
    ap_uint<8>  offs;
    ap_uint<1>  host;
	retransEntry() {}
	retransEntry(ap_uint<16> qpn, ap_uint<24> psn, ibOpCode op, ap_uint<64> laddr, ap_uint<64> raddr, ap_uint<32> len, ap_uint<1> lst, ap_uint<8> offs, ap_uint<1> host)
		:qpn(qpn), psn(psn), opCode(op), localAddr(laddr), remoteAddr(raddr), length(len), lst(lst), offs(offs), host(host) {}
	retransEntry(retransMeta meta, retransAddrLen addrlen)
		:qpn(meta.qpn), psn(meta.psn), opCode(meta.opCode), localAddr(addrlen.localAddr), remoteAddr(addrlen.remoteAddr), length(addrlen.length), lst(addrlen.lst), offs(addrlen.offs), host(addrlen.host) {}
};

struct retransPointerEntry
{
	ap_uint<16>	head;
	ap_uint<16> tail;
	bool valid;
	// ACK that arrived ahead of the responses of the READ request at the head
	ap_uint<24> ackPsn;
	bool acked;
};

typedef enum {INSERT, RELEASE, RX_RETRANS, TIMER_RETRANS} retransOperation ;

struct pointerMeta
{
	retransOperation	op;
	//ap_uint<16>			qpn;
	ap_uint<24>			psn;
	retransPointerEntry entry;
	pointerMeta() {}
	pointerMeta(retransOperation op, ap_uint<24> psn, retransPointerEntry e)
		:op(op), psn(psn), entry(e) {}
};

struct pointerUpdate
{
	ap_uint<16>	qpn;
	retransPointerEntry entry;
	pointerUpdate() {}
	pointerUpdate(ap_uint<16> qpn, retransPointerEntry e)
		:qpn(qpn), entry(e) {}
};

struct retransMetaEntry
{
	ap_uint<24> psn;
	ap_uint<16> next;
	ibOpCode	opCode;
	ap_uint<64> localAddr;
	ap_uint<64> remoteAddr;
	ap_uint<32> length;
    ap_uint<1>  lst;
    ap_uint<8>  offs;
    ap_uint<1>  host;
	bool valid;
	bool isTail;
	retransMetaEntry() {}
	retransMetaEntry(retransEntry& e)
		:psn(e.psn), next(0), opCode(e.opCode), localAddr(e.localAddr), remoteAddr(e.remoteAddr), length(e.length), lst(e.lst), offs(e.offs), host(e.host), valid(true), isTail(true) {}
	retransMetaEntry(ap_uint<16> next)
		:next(next) {}
};

struct retransMetaReq
{
	ap_uint<16> idx;
	retransMetaEntry entry;
	bool write;
	bool append;
	retransMetaReq() {}
	retransMetaReq(ap_uint<16> idx)
		:idx(idx), write(false),  append(false) {}
	retransMetaReq(ap_uint<16> idx, ap_uint<16> next)
		:idx(idx), entry(retransMetaEntry(next)), write(false), append(true) {}
	retransMetaReq(ap_uint<16> idx, retransMetaEntry e)
		:idx(idx), entry(e), write(true), append(false) {}
};

struct pointerReq
{
	ap_uint<16>	qpn;
	bool		lock;
	pointerReq() {}
	pointerReq(ap_uint<16> qpn)
		:qpn(qpn), lock(false) {}
	pointerReq(ap_uint<16> qpn, bool l)
		:qpn(qpn), lock(l) {}
};

/*********************IMPLEMENTATION*********************/

template <int INSTID = 0>
void retrans_pointer_table(	
    stream<pointerReq>&			    pointerReqFifo,
	stream<pointerUpdate>&			pointerUpdFifo,
	stream<retransPointerEntry>& 	pointerRspFifo)
{
#pragma HLS PIPELINE II=1
#pragma HLS INLINE off

	static retransPointerEntry ptr_table[MAX_QPS];
#if defined( __VITIS_HLS__)
	#pragma HLS bind_storage variable=ptr_table type=RAM_1P impl=LUTRAM
#else
	#pragma HLS RESOURCE variable=ptr_table core=RAM_T2P_BRAM
#endif

	static ap_uint<16> pt_lockedQP;
	static bool pt_isLocked = false;
	static bool pt_wait = false;
	static pointerReq pt_req;

	pointerUpdate upd;

	if (!pointerUpdFifo.empty())
	{
		pointerUpdFifo.read(upd);
		ptr_table[upd.qpn] = upd.entry;
		if (pt_lockedQP == upd.qpn)
		{
			// clear up lock
			pt_isLocked = false;
		}
	}
	else if (!pointerReqFifo.empty() && !pt_wait)
	{
		pointerReqFifo.read(pt_req);
		if (pt_req.lock && pt_isLocked)
		{
			// another lock queing up, waiting for an upd to clear prev lock
			pt_wait = true;
		}
		else
		{
			pointerRspFifo.write(ptr_table[pt_req.qpn]);
			if (pt_req.lock)
			{
				// lock is claim, can only read, cannot write
				pt_isLocked = true;
				pt_lockedQP = pt_req.qpn;
			}
		}
	}
	else if (pt_wait && !pt_isLocked)
	{
		// prev lock cleared
		pointerRspFifo.write(ptr_table[pt_req.qpn]);
		pt_isLocked = true;
		pt_lockedQP = pt_req.qpn;
		pt_wait = false;
	}
}

template <int INSTID = 0>
void retrans_meta_table(stream<retransMetaReq>&		meta_upd_req,
						stream<retransMetaEntry>&		meta_rsp)
{
#pragma HLS PIPELINE II=1
#pragma HLS INLINE off

	static retransMetaEntry meta_table[META_TABLE_SIZE];
#if defined( __VITIS_HLS__)
	#pragma HLS bind_storage variable=meta_table type=RAM_T2P impl=BRAM
#else
	#pragma HLS RESOURCE variable=meta_table core=RAM_T2P_BRAM
#endif
	#pragma HLS DEPENDENCE variable=meta_table inter false

	retransMetaReq req;

    if (!meta_upd_req.empty())
    {
        meta_upd_req.read(req);
        if (req.write)
        {
            meta_table[req.idx] = req.entry;
        }
        else if (req.append)
        {
            meta_table[req.idx].next = req.entry.next;
            meta_table[req.idx].isTail = false;
        }
        else
        {
            meta_rsp.write(meta_table[req.idx]);
        }
    }
}

template <int INSTID = 0>
void process_retransmissions(
	stream<retransUpdate>&	        rx2retrans_upd,
    stream<retransRdInit>&          retrans2rx_init,
	stream<retransmission>&         rx2retrans_req,
	stream<retransmission>&         timer2retrans_req,
	stream<retransEntry>&	        tx2retrans_insertRequest,
	stream<pointerReq>&				pointerReqFifo,
	stream<pointerUpdate>&			pointerUpdFifo,
	stream<retransPointerEntry>& 	pointerRspFifo, //TODO reorder
	stream<retransMetaReq>&			metaReqFifo,
	stream<retransMetaEntry>&		metaRspFifo,
	stream<ap_uint<16> >&			freeListFifo,
	stream<ap_uint<16> >&			releaseFifo,
	stream<retransEvent>&			retrans2event,
	stream<bool>&					retrans2rx_rsp,
	stream<ackMeta>&				retrans2ackMeta
) {
#pragma HLS PIPELINE II=1
#pragma HLS INLINE off

	enum retransStateType {MAIN, INSERT_0, INSERT_1, UPDATE_0, UPDATE_1, RETRANS_0, RETRANS_1, RETRANS_2, TIMER_RETRANS_0, GIVE_UP};
	static retransStateType rt_state = MAIN;
	static retransUpdate update;
	static ap_uint<16> curr;
	static ap_uint<16> newMetaIdx;
	static retransEntry insert;
	static retransmission retrans;
	static retransMetaEntry meta; //TODO register needed??
	static retransPointerEntry ptrMeta;
	static bool valid; // verdict on the current update
	static bool deferred; // applying an ACK that arrived ahead of the READ responses

	switch (rt_state)
	{
	case MAIN:
		// Inserts first: an ACK must not overtake the insert of a request it acknowledges
		if (!tx2retrans_insertRequest.empty() && !freeListFifo.empty())
		{
			newMetaIdx = freeListFifo.read();					// check whether we still have place to insert into `retrans meta table`
			tx2retrans_insertRequest.read(insert);
			pointerReqFifo.write(pointerReq(insert.qpn, true));	// enquire whether we have previous req for this qpn
			rt_state = INSERT_0;
			std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: inserting new meta, psn " << std::hex << insert.psn << ", occupying pointer " << newMetaIdx << std::endl;
		}
		else if (!rx2retrans_upd.empty())
		{
			rx2retrans_upd.read(update);
			pointerReqFifo.write(pointerReq(update.qpn, true)); // enquire whether we have previous req for this qpn
			rt_state = UPDATE_0;
			std::cout << std::hex << "[PROCESS RETRANSMISSION " << INSTID << "]: updating " << update.latest_acked_req << std::endl;
		}
		else if (!rx2retrans_req.empty())
		{
			rx2retrans_req.read(retrans);
			std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: RX Retransmit triggered!!" << std::endl;
			pointerReqFifo.write(pointerReq(retrans.qpn)); 		// enquire whether we have previous req for this qpn
			rt_state = RETRANS_0;
		}
		else if (!timer2retrans_req.empty())
		{
			std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: TIMER Retransmit triggered!!" << std::endl;
			timer2retrans_req.read(retrans);
			// Uses always head psn
			pointerReqFifo.write(pointerReq(retrans.qpn)); 		// enquire whether we have previous req for this qpn
			rt_state = TIMER_RETRANS_0;
		}
		break;
	case INSERT_0:
		if (!pointerRspFifo.empty())
		{
			pointerRspFifo.read(ptrMeta);
			if (!ptrMeta.valid)
			{
				// First request for this qpn, write into both `Retrans Pointer Table`, `Retrans Meta Table`
				ptrMeta.valid = true;
				ptrMeta.head = newMetaIdx;
				ptrMeta.tail = newMetaIdx;
				metaReqFifo.write(retransMetaReq(newMetaIdx, retransMetaEntry(insert)));
				pointerUpdFifo.write(pointerUpdate(insert.qpn, ptrMeta));
				rt_state = MAIN;
				std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: inserting new entry at qpn " << insert.qpn << ", last " << insert.lst << std::endl;
			}
			else
			{
				// Update the existing "tail" entry in `Retrans Meta Table` with next=newMetaIdx
				metaReqFifo.write(retransMetaReq(ptrMeta.tail, newMetaIdx));
				// Update the tail pointer to the next index in `Retrans Meta Table`
				ptrMeta.tail = newMetaIdx;
				rt_state = INSERT_1;
				std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: appending entry at qpn " << insert.qpn << std::endl;
			}
		}
		break;
	case INSERT_1:
		// Add new entry into `Retrans Meta Table`
		metaReqFifo.write(retransMetaReq(newMetaIdx, retransMetaEntry(insert)));
		// updates `Retrans Pointer Table` with new "tail"
		pointerUpdFifo.write(pointerUpdate(insert.qpn, ptrMeta));
		rt_state = MAIN;
		break;
	case UPDATE_0:
		if (!pointerRspFifo.empty())
		{
            std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: state UPDATE_0 init entry" << std::endl;
			pointerRspFifo.read(ptrMeta);
			if (ptrMeta.valid)
			{
                std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: state UPDATE_0 valid meta entry" << std::endl;
				// Enquire the first uncleared index (head) in `Retrans Meta Table`
				metaReqFifo.write(retransMetaReq(ptrMeta.head));
				curr = ptrMeta.head;
				valid = false;
				deferred = false;
				rt_state = UPDATE_1;
			}
			else
			{
				// Nothing outstanding, e.g. a duplicate ACK
				std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: state UPDATE_0 invalid meta entry" << std::endl;
				retrans2rx_rsp.write(false);
				// Release lock
				pointerUpdFifo.write(pointerUpdate(update.qpn, ptrMeta));
				rt_state = MAIN;
			}
		}
		break;
	case UPDATE_1:
		// Walk the list from the head: an ACK acknowledges every WRITE/SEND up to its PSN, a read response
		// those before it. Each of them is released and reported to the flow control (one ackMeta per slot).
		// A READ request is only released by its own responses, which have to arrive in order.
		// An update is valid if it acknowledged something without passing an outstanding READ request.
		if (!metaRspFifo.empty())
		{
			metaRspFifo.read(meta);

			bool isAck = (update.op_code == RC_ACK);
			bool isRead = (meta.opCode == RC_RDMA_READ_REQUEST);
			ap_uint<24> ackPsn = isAck ? update.latest_acked_req : ap_uint<24>(update.latest_acked_req - 1);
			// head psn <= ackPsn, with wrap-around
			bool covered = meta.valid && ap_uint<24>(ackPsn - meta.psn) < 0x800000;
			bool release = false;
			bool done = true;

			if (covered && !isRead)
			{
				std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: state UPDATE_1 ack update, psn " << meta.psn << std::endl;
				retrans2ackMeta.write(ackMeta(RC_ACK, update.qpn, meta.host, meta.localAddr(51,48), meta.localAddr(53,52), meta.lst));
				release = true;
				// The next entry may be acknowledged as well
				done = meta.isTail;
				valid = isAck;
			}
			else if (!isAck && isRead && meta.valid && meta.psn == update.latest_acked_req)
			{
				// Address forwarding
				retrans2rx_init.write(retransRdInit(meta.localAddr, meta.lst, meta.host));
				std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: state UPDATE_1 forwarding local address, laddr " << meta.localAddr << ", last" << meta.lst << std::endl;
				valid = true;

				if (update.op_code == RC_RDMA_READ_RESP_FIRST || update.op_code == RC_RDMA_READ_RESP_MIDDLE)
				{
					// Packet update
					meta.localAddr += PMTU;
					meta.remoteAddr += PMTU;
					meta.length -= PMTU;
					meta.psn += 1;
					// Update meta table
					metaReqFifo.write(retransMetaReq(curr, retransMetaEntry(meta)));
					std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: state UPDATE_1 packet update, psn " << meta.psn << ", laddr " << meta.localAddr << ", raddr " << meta.remoteAddr << ", len " << meta.length << std::endl;
				}
				else
				{
					release = true;
					if (ptrMeta.acked)
					{
						// The READ is complete: the ACK that arrived ahead of its responses takes effect
						update = retransUpdate(update.qpn, ptrMeta.ackPsn, RC_ACK);
						ptrMeta.acked = false;
						deferred = true;
						done = meta.isTail;
					}
				}
			}
			else if (isAck && covered)
			{
				// The ACK passes an outstanding READ request: keep it until the READ is complete
				ptrMeta.ackPsn = update.latest_acked_req;
				ptrMeta.acked = true;
				valid = deferred;
			}

			if (release)
			{
				// Move index
				ptrMeta.head = meta.next;
				ptrMeta.valid = !meta.isTail;

				// Clear free list
				releaseFifo.write(curr);
				curr = meta.next;
			}

			if (!done)
			{
				metaReqFifo.write(retransMetaReq(meta.next));
			}
			else
			{
				retrans2rx_rsp.write(valid);
				// update the lock
				pointerUpdFifo.write(pointerUpdate(update.qpn, ptrMeta));
				// return to main
				rt_state = MAIN;
			}
		}
		break;
	case RETRANS_0:
		if (!pointerRspFifo.empty())
		{
			std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: NAK, retransmitting qpn " << retrans.qpn << std::endl;
			pointerRspFifo.read(ptrMeta);
			rt_state = MAIN;
			if (ptrMeta.valid)
			{
				// Enquire the first uncleared index (head) in `Retrans Meta Table`
				metaReqFifo.write(retransMetaReq(ptrMeta.head));
				curr = ptrMeta.head;
				rt_state = RETRANS_1;
			}
		}
		break;
	case RETRANS_1:
		// loop until we get the psn "head" for retransmission
		if (!metaRspFifo.empty())
		{
			metaRspFifo.read(meta);
			rt_state = MAIN;
			if (meta.valid)
			{
				if (meta.isTail)
				{
					// this should ideally not happen
					// requested retransmission psn not stored
					std::cout << "[PROCESS RETRANSMISSION " << INSTID << "]: state RETRANS_1 trying to retransmit psn that is ACKed" << std::endl;
					rt_state = MAIN;
				}
				else
				{
					// traversing the list
					metaReqFifo.write(retransMetaReq(meta.next));
				}

				// check if we should start retransmitting
				if (meta.psn == retrans.psn)
				{
					std::cout << std::hex << "[PROCESS RETRANSMISSION " << INSTID << "]: retransmitting psn " << meta.psn << std::endl;
					retrans2event.write(retransEvent(meta.opCode, retrans.qpn, meta.localAddr, meta.remoteAddr, meta.length, meta.psn, meta.lst, meta.offs));
					if (!meta.isTail)
					{
						rt_state = RETRANS_2;
					}
				}
				else if (!meta.isTail)
				{
					// keep traversing
					rt_state = RETRANS_1;
				}
			}
		}
		break;
	case RETRANS_2:
		// Retransmit everything until reach tail
		if (!metaRspFifo.empty())
		{
			metaRspFifo.read(meta);
			rt_state = MAIN;
			if (meta.valid)
			{
				if (!meta.isTail)
				{
					// keep retransmitting
					metaReqFifo.write(retransMetaReq(meta.next));
					rt_state = RETRANS_2;
				}
				std::cout << std::hex << "[PROCESS RETRANSMISSION " << INSTID << "]: retransmitting psn " << meta.psn << std::endl;
				retrans2event.write(retransEvent(meta.opCode, retrans.qpn, meta.localAddr, meta.remoteAddr, meta.length, meta.psn, meta.lst, meta.offs));
			}
		}
		break;
	case TIMER_RETRANS_0:
		if (!pointerRspFifo.empty())
		{
			std::cout << std::hex << "[PROCESS RETRANSMISSION " << INSTID << "]: timed out, retransmitting qpn " << retrans.qpn << std::endl;
			pointerRspFifo.read(ptrMeta);
			if (ptrMeta.valid)
			{
				// Get continuous stream of meta entries
				metaReqFifo.write(retransMetaReq(ptrMeta.head));
				curr = ptrMeta.head;
				rt_state = retrans.giveUp ? GIVE_UP : RETRANS_2;
			}
			else
			{
				rt_state = MAIN;
			}
		}
		break;
	case GIVE_UP:
		// Release every request of the QP; lst=0 frees its slot in the flow control without a completion
		if (!metaRspFifo.empty())
		{
			metaRspFifo.read(meta);
			ibOpCode op = (meta.opCode == RC_RDMA_READ_REQUEST) ? RC_RDMA_READ_RESP_ONLY : RC_ACK;
			retrans2ackMeta.write(ackMeta(op, retrans.qpn, meta.host, meta.localAddr(51,48), meta.localAddr(53,52), 0));
			releaseFifo.write(curr);
			curr = meta.next;
			if (!meta.isTail)
			{
				metaReqFifo.write(retransMetaReq(meta.next));
			}
			else
			{
				ptrMeta.valid = false;
				ptrMeta.acked = false;
				pointerUpdFifo.write(pointerUpdate(retrans.qpn, ptrMeta));
				rt_state = MAIN;
			}
		}
		break;
	} // switch
}

template <int INSTID = 0>
void freelist_handler(	stream<ap_uint<16> >& rt_releaseFifo,
						stream<ap_uint<16> >& rt_freeListFifo)
{
#pragma HLS PIPELINE II=1
#pragma HLS INLINE off

	static ap_uint<16> freeListCounter = 0;
	#pragma HLS reset variable=freeListCounter

	if (!rt_releaseFifo.empty())
	{
		rt_freeListFifo.write(rt_releaseFifo.read());
	}
	// for initialistion to load all pointers into the FIFO
	else if (freeListCounter < META_TABLE_SIZE && !rt_freeListFifo.full())
	{
		rt_freeListFifo.write(freeListCounter);
		freeListCounter++;
	}
}

template <int INSTID = 0>
void retransmitter(	
	stream<retransUpdate>&	rx2retrans_upd,
    stream<retransRdInit>&  retrans2rx_init,
	stream<retransmission>& rx2retrans_req,
	stream<retransmission>& timer2retrans_req,
	stream<retransEntry>&	tx2retrans_insertRequest,
	stream<retransEvent>&	retrans2event,
	stream<bool>&			retrans2rx_rsp,
	stream<ackMeta>&		retrans2ackMeta
) {
//#pragma HLS DATAFLOW
//#pragma HLS INTERFACE ap_ctrl_none register port=return
#pragma HLS INLINE

	static stream<pointerReq>				rt_pointerReqFifo("rt_pointerReqFifo");
	static stream<pointerUpdate>			rt_pointerUpdFifo("rt_pointerUpdFifo");
	static stream<retransPointerEntry> 		rt_pointerRspFifo("rt_pointerRspFifo"); //TODO reorder
	#pragma HLS STREAM depth=2 variable=rt_pointerReqFifo
	#pragma HLS STREAM depth=2 variable=rt_pointerUpdFifo
	#pragma HLS STREAM depth=2 variable=rt_pointerRspFifo

	static stream<retransMetaReq>				rt_metaReqFifo("rt_metaReqFifo");
	static stream<retransMetaEntry>			rt_metaRspFifo("rt_metaRspFifo");
	#pragma HLS STREAM depth=2 variable=rt_metaReqFifo
	#pragma HLS STREAM depth=2 variable=rt_metaRspFifo

	static stream<ap_uint<16> > rt_freeListFifo("rt_freeListFifo");
	#pragma HLS STREAM depth=META_TABLE_SIZE variable=rt_freeListFifo
	static stream<ap_uint<16> > rt_releaseFifo("rt_releaseFifo");
	#pragma HLS STREAM depth=2 variable=rt_releaseFifo

	freelist_handler<INSTID>(rt_releaseFifo, rt_freeListFifo);

	retrans_pointer_table<INSTID>(rt_pointerReqFifo, rt_pointerUpdFifo, rt_pointerRspFifo);

	retrans_meta_table<INSTID>( rt_metaReqFifo,
						rt_metaRspFifo);

	process_retransmissions<INSTID>(
		rx2retrans_upd,
        retrans2rx_init,
		rx2retrans_req,
		timer2retrans_req,
		tx2retrans_insertRequest,
		rt_pointerReqFifo,
		rt_pointerUpdFifo,
		rt_pointerRspFifo,
		rt_metaReqFifo,
		rt_metaRspFifo,
		rt_freeListFifo,
		rt_releaseFifo,
		retrans2event,
		retrans2rx_rsp,
		retrans2ackMeta
	);
}
