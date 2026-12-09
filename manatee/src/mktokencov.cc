// Copyright (c) 2021-2026 Ondrej Herman

// mktokencov: computes the token coverage of structure attribute values:
// for each value, the number of positions covered by the structures having
// that value (only positions within a subcorpus with -s). A MULTIVALUE
// value also adds its coverage to each of its parts. Manatee reads the
// result as the "token:l" statistic of the attribute; compilecorp runs
// mktokencov for all structures after encodevert.
//
// Usage: mktokencov CORPUS [STRUCTURE [ATTRIBUTE]] [-o BASE] [-s SUBCPATH]
//   STRUCTURE, ATTRIBUTE  only this structure, or only this attribute of
//                         it (default: all structures and attributes)
//   -o BASE      output path prefix (default: the corpus PATH, or with -s
//                the subcorpus path without ".subc" plus ".")
//   -s SUBCPATH  count only positions within this subcorpus (.subc file)
// Output: BASE STRUCT.ATTR.token, one unsigned 64-bit count per value ID.

#include <inttypes.h>
#include <iostream>
#include "corpus.hh"
#include "subcorp.hh"
#include "fingetopt.hh"

// Prints the usage message to standard error.
void usage(char **argv) {
    std::cerr << "usage: " << argv[0] << " CORPUS [STRUCTURE [ATTRIBUTE]] [-o BASE] [-s SUBCPATH]" << std::endl
        << "count corpus positions covered by structure attribute values" << std::endl;
}

// Starts a log line on standard error with a time stamp and the program
// name; returns the stream.
std::ostream& log() {
    const time_t now = time(0);
    char buffer[32];
    strftime(buffer, 32, "[%Y%m%d-%H:%M:%S]", localtime(&now));
    std::cerr << buffer << " mktokencov: ";
    return std::cerr;
}

// Grows the malloc()ed buffer `ptr` of `allocsize` bytes to at least
// `needed` bytes, updating both; throws MemoryAllocationError naming
// `where` on failure.
inline void ensuresize (char *&ptr, int &allocsize, int needed,
                                const char *where)
{
    if (allocsize >= needed) return;
    char *p = (char *)realloc (ptr, needed);
    if (!p)
        throw MemoryAllocationError (where);
    allocsize = needed;
    ptr = p;
}

// Adds the coverage of each MULTIVALUE value of `attr` that consists of
// several parts to the coverage of each part; `tokencov` holds the
// coverage per ID. The parts are separated by the character `multisep`,
// or are single bytes if it is empty.
void update_multivalue(PosAttr *attr, std::vector<uint64_t> &tokencov, const char *multisep) {
    for(int oid = 0; oid < attr->id_range(); oid++) {
        const char *full_value = attr->id2str(oid);
        if(!multisep || *multisep == 0) {  // zero-length MULTISEP, attribute value is split into bytes
            if(strlen(full_value) <= 1)
		continue;
            for(size_t i = 0; i < strlen(full_value) - 1; i++) {
                const char new_val[] = {full_value[i], 0};
                int nid = attr->str2id(new_val);
                tokencov[nid] += tokencov[oid];
            }
        } else {  // MULTISEP is a single byte delimiter
            if (strchr(full_value, *multisep) == NULL)
                continue;
            static int value_len = 0;
            static char *value = NULL;
            ensuresize (value, value_len, strlen (full_value) +1, "store_multival");
            value[0] = 0;
            strncat (value, full_value, value_len -1);
            for (char *s = strtok (value, multisep); s; s = strtok (NULL, multisep)) {
                int nid = attr->str2id(s);
                tokencov[nid] += tokencov[oid];
            }
        }
    }
}

// Returns the number of positions shared by the ranges [abeg, aend) and
// [bbeg, bend).
uint64_t intersect_size(const Position &abeg, const Position &aend,
                const Position &bbeg, const Position &bend) {
    if (bbeg > aend || bend < abeg) return 0;
    else return std::min(aend, bend) - std::max(abeg, bbeg);
}

// Computes the token coverage of the attributes `attrnames` of structure
// `structname` and writes BASE STRUCT.ATTR.token for each; with a
// subcorpus `subc` (or NULL), only positions within it count. Does nothing
// for an empty attribute list.
void write_tokenfile(Corpus *corp, SubCorpus *subc, string &structname, vector<string> &attrnames, string &base) {
    if (attrnames.empty()) {
        log() << "skipping token coverage calculation for structure "
              << structname << " without attributes" << std::endl;
	return;
    }
    Structure *struc = corp->get_struct(structname);
    RangeStream *structure = struc->rng->whole();

    std::vector<ToFile<uint64_t>*> ofs;
    std::vector<IDIterator*> its;
    std::vector<std::vector<uint64_t>> tokencov;
    std::vector<PosAttr*> attrs;
    for (auto attrname: attrnames) {
        string fname = base + structname + "." + attrname + ".token";
        log() << "preparing " << fname << std::endl;

        ofs.push_back(new ToFile<uint64_t>(fname));
        PosAttr *attr = struc->get_attr(attrname);
        attrs.push_back(attr);
        its.push_back(attr->posat(0));
        tokencov.push_back(vector<uint64_t>(attr->id_range()));
    }

    log() << "calculating token coverage for " << structname << std::endl;

    if (subc) {
        ranges *subcorp = subc->subcorp;
        uint64_t subc_firstnum = 0, subc_lastnum = 0;

        while (!structure->end()) {
            // extend the active subcorpus area
            while (structure->peek_end() > subcorp->end_at(subc_lastnum) &&
                    subc_lastnum < (uint64_t) subcorp->size())
                subc_lastnum++;

            while (subc_firstnum+1 < (uint64_t) subcorp->size() &&
                    subcorp->beg_at(subc_firstnum+1) <= structure->peek_beg())
                subc_firstnum++;

            size_t len = 0;
            for (uint64_t i = subc_firstnum; i <= subc_lastnum; i++)
                len += intersect_size(
                    subcorp->beg_at(i), subcorp->end_at(i),
                    structure->peek_beg(), structure->peek_end());

            for (size_t i = 0; i < its.size(); i++) {
                uint32_t structattrid = its[i]->next();
                tokencov[i][structattrid] += len;
            }

            structure->next();
        }
    } else {
        while (!structure->end()) {
            uint64_t len = structure->peek_end() - structure->peek_beg();
            for (size_t i = 0; i < its.size(); i++) {
                uint32_t structattrid = its[i]->next();
                tokencov[i][structattrid] += len;
            }
            structure->next();
        }
    }

    delete structure;

    for (size_t i = 0; i < attrs.size(); i++) {
        auto ao = struc->conf->find_attr(attrs[i]->name);
        if (struc->conf->str2bool(ao["MULTIVALUE"])) {
            log() << "updating multivalue coverage for " << attrs[i]->name << std::endl;
            std::string multisep = ao["MULTISEP"];
            if (multisep.length())
                multisep = multisep.substr(0, 1);
            update_multivalue(attrs[i], tokencov[i], multisep.c_str());
        }
    }

    log() << "writing token coverage for " << structname << std::endl;

    for (size_t i = 0; i < attrs.size(); i++) {
        for (uint64_t cov: tokencov[i])
            ofs[i]->put(cov);
        delete ofs[i];
        delete its[i];
    }

    log() << "finished writing token coverage for " << structname << std::endl;
}


int main (int argc, char **argv) {
    string corpname, structname, attrname, subc, base;

    int c;
    while ((c = getopt (argc, argv, "s:o:h")) != -1) {
        switch(c) {
            case 's':
                subc = optarg;
                break;
            case 'o':
                base = optarg;
                break;
            case 'h':
            default:
                usage(argv);
                return 1;
        }
    }

    switch (argc - optind) {
    case 3: attrname = argv[optind+2];
    case 2: structname = argv[optind+1];
    case 1: corpname = argv[optind];
        break;
    default:
        usage(argv);
        return 1;
    }

    try {
        log() << "opening corpus " << corpname << std::endl;
        Corpus *corp = new Corpus(corpname);
        std::vector<string> attrnames;

        SubCorpus *subcorp = 0;
        if (not subc.empty()) {
            log() << "opening subcorpus " << subc << std::endl;
            subcorp = new SubCorpus(corp, subc, false);
        }

        if (base.empty()) {
            if (not subc.empty()) base = subc.substr(0, subc.size() - 5) + ".";
            else base = corp->get_conf("PATH");
        }
        log() << "output prefix is " << base << std::endl;

        if (!structname.empty() && !attrname.empty()) {
            attrnames.push_back(attrname);
            write_tokenfile(corp, subcorp, structname, attrnames, base);
        } else if (!structname.empty() && attrname.empty()) {
			std::stringstream ss (corp->get_struct(string(structname))->get_conf("ATTRLIST"));
            while (getline(ss, attrname, ','))
                attrnames.push_back(attrname);
            write_tokenfile(corp, subcorp, structname, attrnames, base);
        } else {
			std::stringstream sss (corp->get_conf("STRUCTLIST"));
            while (getline(sss, structname, ',')) {
				std::stringstream ss (corp->get_struct(string(structname))->get_conf("ATTRLIST"));
                attrnames.clear();
                while (getline(ss, attrname, ','))
                    attrnames.push_back(attrname);
                write_tokenfile(corp, subcorp, structname, attrnames, base);
            }
        }

        if (subcorp) delete subcorp;
        delete corp;
    } catch (std::exception &e) {
        log() << "ERROR: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}

