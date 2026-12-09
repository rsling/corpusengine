// Copyright (c) 2011-2018  Pavel Rychly, Milos Jakubicek

// mkvirt: compiles a virtual corpus (VIRTUAL option, doc/virtdef.txt), made
// of ranges of other corpora (segments). Only lexicons, ID mappings and
// frequencies are built; texts, reverse indexes and structures are taken
// from the segment corpora when the virtual corpus is used. compilecorp
// runs it instead of encodevert for corpora with VIRTUAL.
//
// Usage: mkvirt [-v] [-d] [-n] [-a ATTRLIST] CORPUS
//   -v           verbose
//   -d           do not run mkdynattr for dynamic attributes
//   -n           do not prune the lexicons (all segments are whole corpora)
//   -a ATTRLIST  compile only these attributes (comma-separated, may
//                contain STRUCT.ATTR; default: ATTRLIST and STRUCTATTRLIST
//                of the configuration)
// Output, for each non-dynamic attribute ATTR (or STRUCT.ATTR) in the
// corpus directory: the lexicon merged from all segments (ATTR.lex*,
// ATTR.fsa), the frequencies ATTR.frq and, for each segment N, the ID
// mappings ATTR.segN.nid (segment ID to virtual ID) and ATTR.segN.oid
// (virtual ID to segment ID, -1 if absent). Without -n, values not
// occurring in the virtual corpus are pruned from the lexicon and the
// frequencies are counted in it; with -n they are summed from the segments.
// A segment lacking an attribute has its DEFAULTVALUE everywhere.

#include "writelex.hh"
#include "log.hh"
#include "virtcorp.hh"
#include "corpus.hh"
#include "util.hh"
#include <sstream>
#include <fstream>
#include <iostream>
#include <ios>
#include <memory>


using namespace std;


// Copies the file `fromn` to `ton`.
void copy_file (const string& fromn, const string& ton)
{
    ifstream infile(fromn.c_str(), ios_base::binary);
    ofstream outfile(ton.c_str(), ios_base::binary);
    outfile << infile.rdbuf();
}

// Returns ".seg<num><suffix>", the infix of the files of segment `num`, in
// a static buffer overwritten by the next call.
const char* n2str (int num, const char *suffix)
{
    static char str[16];
    sprintf (str, ".seg%i%s", num, suffix);
    return str;
}


// Writes TARGET.oid, the inverse of the mapping TARGET.nid of a segment
// (segment ID to virtual ID): for each of the `lexsize` virtual IDs the
// segment ID, or -1. `target` is ATTRPATH.segN.
void compute_orgid (const string& target, int lexsize)
{
    vector<int> org (lexsize, -1);
    FromFile<int32_t> newidf (target + ".nid");
    for (int id=0; !newidf; ++newidf, id++)
        if (*newidf != -1)
            org[*newidf] = id;

    ToFile<int32_t> orgidf (target + ".oid");
    for (int id=0; id < lexsize; id++)
        orgidf(org[id]);
}

// Builds the lexicon TARGET.* of attribute `attrname` merged from all
// segments of `vcorp` (in segment order), with the mappings
// TARGET.segN.nid and .oid; a segment without the attribute contributes
// the single value `defvalue`. Writes a placeholder TARGET.frq holding one
// zero. Returns the size of the merged lexicon.
size_t make_full_lex (VirtualCorpus *vcorp, const string& attrname,
                    const string& target, const char* defvalue, bool verbose)
{
    if (verbose)
        CERR << "lexicon:" << attrname << ", " << target << endl;
    PosAttr *a;
    /*
    size_t first = 0;
    for (first = 0; first < vcorp->segs.size(); first++) {
        try {
            a = vcorp->segs[first].corp->get_attr(attrname);
        } catch (AttrNotFound&) {
            if (first == vcorp->segs.size() - 1) {
                CERR << "error: attribute '" << attrname
                     << "' not present in any corpus" << endl;
                throw;
            } else {
                CERR << "warning: attribute '" << attrname
                     << "' not present in corpus '"
                     << vcorp->segs[first].corp->get_conffile() << "'" << endl;
                continue;
            }
        }
        copy_file (a->attr_path + ".lex", target + ".lex");
        copy_file (a->attr_path + ".lex.idx", target + ".lex.idx");
        copy_file (a->attr_path + ".lex.srt", target + ".lex.srt");
        {
            ToFile<int32_t> newid (target + n2str(first, ".nid"));
            int id, id_range = a->id_range();
            for (id = 0; id < id_range; id++)
                newid(id);
            // closing newid -- .seg0.nid
        }
        break;
    }*/

    write_fsalex wl (target, true, false);
    /* for (size_t i = 0; i < first; i++) {
        ToFile<int32_t> newid (target + n2str(i, ".nid"));
        newid (wl.str2id (defvalue));
    } */
    for (size_t i = 0; i < vcorp->segs.size(); i++) {
        if (verbose)
            CERR << "lexicon: seg:" << i << endl;
        ToFile<int32_t> newid (target + n2str(i, ".nid"));

        try {
            a = vcorp->segs[i].corp->get_attr(attrname);
        } catch (AttrNotFound&) {
            CERR << "warning: attribute '" << attrname
                 << "' not present in corpus '"
                 << vcorp->segs[i].corp->get_conffile() << "'" << endl;
            newid (wl.str2id (defvalue));
            continue;
        }

        int id, id_range = a->id_range();
        if (verbose)
            CERR << "lexicon: adding ids:" << id_range << endl;
        for (id = 0; id < id_range; id++)
            newid (wl.str2id (a->id2str (id)));
    }

    ToFile<int64_t> freqs (target + ".frq");
    freqs(0);

    for (size_t i = 0; i < vcorp->segs.size(); i++)
        compute_orgid (target + n2str(i, ""), wl.size());
    return wl.size();
}

// Writes TARGET.frq: for each of the `lexsize` merged values the sum of
// its frequencies in the segment corpora (whole corpora, see -n), using
// the TARGET.segN.nid mappings; segments without the attribute add
// nothing.
void write_full_frq(VirtualCorpus *vcorp, const string &attrname,
       const string &target, const size_t lexsize)
{
    vector<int64_t> freqs(lexsize, 0);

    for(size_t i = 0; i < vcorp->segs.size(); i++) {
        MapBinFile<int32_t> tonewid(target + n2str(i, ".nid"));
        try {
            PosAttr *a = vcorp->segs[i].corp->get_attr(attrname);
            size_t r = a->id_range();
            unique_ptr<FreqIter> fi(a->iter_freqs());
            for(size_t j = 0; j < r; j++) {
                int64_t f = fi->next();
                int ni = tonewid[j];
                freqs[ni] += f;
            }
        } catch (AttrNotFound&) {}
    }

    ToFile<int64_t> frqfile (target + ".frq");
    for(size_t i = 0; i < lexsize; i++) {
        frqfile.put(freqs[i]);
    }
}

// Rewrites the lexicon TARGET.* of the virtual attribute `pa` keeping only
// the values that occur in the virtual corpus, in ID order, and writes
// their frequencies to TARGET.frq.
void prune_lex (PosAttr *pa, const string& target, bool verbose)
{
    if (verbose)
        CERR << "lexicon: pruning lexicon" << endl;
    const string tmptarget = target + ".tmp";
    {
    int id_range = pa->id_range();
    write_fsalex new_lex (tmptarget, true, false);
    ToFile<int64_t> freqs (tmptarget + ".frq");
    for (int i = 0; i < id_range; i++) {
        FastStream *s = pa->id2poss(i);
        Position fin = s->final();
        NumOfPos frq = 0;
        while (s->next() < fin)
            frq++;
        delete s;
        if (frq) {
            new_lex.str2id (pa->id2str (i));
            freqs (frq);
        }
    }
    } // new_lex, freqs
    checked_rename(tmptarget + ".lex", target + ".lex");
    checked_rename(tmptarget + ".fsa", target + ".fsa");
    checked_rename(tmptarget + ".lex.idx", target + ".lex.idx");
    checked_rename(tmptarget + ".lex.srt", target + ".lex.srt");
    checked_rename(tmptarget + ".lex.isrt", target + ".lex.isrt");
    checked_rename(tmptarget + ".frq", target + ".frq");
}

// Rewrites the mappings TARGET.segN.nid and .oid of all segments of
// `vcorp` for the lexicon at `target` (after prune_lex()); segment values
// missing from it map to -1. A segment without attribute `attr` maps its
// single value `defvalue`.
void recompute_mappings (VirtualCorpus *vcorp, const string& attr,
                         const string& target, const char* defvalue,
                         bool verbose)
{
    lexicon *wl = new_lexicon (target);
    for (size_t i = 0; i < vcorp->segs.size(); i++) {
        if (verbose)
            CERR << "lexicon: mapping:" << i << endl;
        {
        PosAttr *a;
        ToFile<int32_t> newid (target + n2str(i, ".nid"));
        try {
            a = vcorp->segs[i].corp->get_attr (attr);
            for (int id = 0; id < a->id_range(); id++)
                newid (wl->str2id (a->id2str (id)));
        } catch (AttrNotFound&) {
            newid (wl->str2id (defvalue));
        }
        } // newid
        compute_orgid (target + n2str(i, ""), wl->size());
    }
    delete wl;
}

// Prints the usage message to standard error.
void usage()
{
    cerr << "Usage: mkvirt [-d] [-v] [-a ATTRLIST] CORPUS\n"
         << "Options:\n"
         << "-v           verbose\n"
         << "-d           skip creating dynamic attributes\n"
         << "-n           do not prune lexicons (segments cover whole corpora)\n"
         << "-a ATTRLIST  compile only attributes in comma delimited\n"
         << "             ATTRLIST, may contain <struct>.<attr> attributes\n";
}

int main (int argc, char **argv) 
{
    string attrlist, structattrlist;
    bool skip_dynamic = false;
    bool verbose = false;
    bool prune = true;
    int c;
    while ((c = getopt (argc, argv, "?hvdna:")) != -1)
        switch (c) {
        case 'd':
            skip_dynamic = true;
            break;
        case 'v':
            verbose = true;
            break;
        case 'a':
            {
            istringstream as (optarg);
            string attrname;
            while (getline (as, attrname, ',')) {
                if (strchr (attrname.c_str(), '.'))
                    structattrlist += attrname + ",";
                else
                    attrlist += attrname + ",";
            }
            if (!attrlist.empty())
                attrlist.erase(attrlist.length() - 1);
            if (!structattrlist.empty())
                structattrlist.erase(structattrlist.length() - 1);
            }
            break;
        case 'n':
            prune = false;
            break;
        case 'h':
        case '?':
            usage();
            return 2;
        default:
            cerr << "mkvirt: unknown option (" << c << ")" << endl;
            usage();
            return 2;
        }

    const char *corpname;
    if (optind < argc) {
        corpname = argv [optind];
    } else {
        usage();
        return 2;
    }

    try {
        Corpus corp(corpname);
        if (attrlist.empty() && structattrlist.empty()) {
            attrlist = corp.get_conf("ATTRLIST");
            structattrlist = corp.get_conf("STRUCTATTRLIST");
        }
        VirtualCorpus *vcorp = setup_virtcorp (corp.get_conf("VIRTUAL"));
        if (vcorp->segs.empty())
            return 2;

        string corp_path = corp.get_conf("PATH");
        if (*(corp_path.end() -1) == '/') // for windows
            corp_path.erase (corp_path.length() -1);
        struct stat dir_st;
        if (stat (corp_path.c_str(), &dir_st) < 0) {
        #if defined __MINGW32__
            #define mkdir_args
        #else
            #define mkdir_args , S_IRWXU | S_IRWXG | S_IXOTH | S_IROTH
        #endif
            if (mkdir (corp_path.c_str() mkdir_args)) {
                CERR << "mkvirt: cannot make directory `" << corp_path << "'" << endl;
                return 1;
            }
        }
        corp_path += '/';

        istringstream as (attrlist);
        string attrname;
        while (getline (as, attrname, ',')) {
            if (corp.get_conf(attrname+".DYNAMIC") != "")
                continue;
            const string &defvalue = corp.get_conf(attrname+".DEFAULTVALUE");
            const string path = corp_path + attrname;
            size_t lexsize = make_full_lex(vcorp, attrname, path, defvalue.c_str(), verbose);
            if(prune) {
                prune_lex (corp.get_attr (attrname), path, verbose);
                recompute_mappings (vcorp, attrname, path, defvalue.c_str(), verbose);
            } else {
                write_full_frq(vcorp, attrname, path, lexsize);
            }
        }
 
        istringstream ss (structattrlist);
        while (getline (ss, attrname, ',')) {
            if (corp.get_conf(attrname+".DYNAMIC") != "")
                continue;

            string strucname (attrname, 0, attrname.find ('.'));
            string atname (attrname, attrname.find ('.') +1);
            VirtualCorpus *vscorp = virtcorp2virtstruc (vcorp, strucname);

            const string path = corp_path + attrname;
            const string &defvalue = corp.get_conf(attrname+".DEFAULTVALUE");
            size_t lexsize = make_full_lex (vscorp, atname, path, defvalue.c_str(), verbose);
            if(prune) {
                Structure *struc = corp.get_struct (strucname);
                prune_lex (struc->get_attr (atname), path, verbose);
                recompute_mappings (vcorp, attrname, path, defvalue.c_str(), verbose);
            } else {
                write_full_frq(vcorp, attrname, path, lexsize);
            }
            delete vscorp;
        }
        delete vcorp;
        // create dynamic attributes
        if (!skip_dynamic) {
            stringstream ds;
            ds << attrlist << "," << structattrlist;
            while (getline (ds, attrname, ',')) {
                if (attrname.empty() || corp.get_conf(attrname+".DYNAMIC") == "")
                    continue;
                CERR << "Creating dynamic attribute " << attrname << endl;
                stringstream cmd;
                cmd << "mkdynattr " << corpname << " " << attrname;
                if (system (cmd.str().c_str()) != 0)
                    CERR << "ERROR: failed to create dynamic attribute "
                         << attrname << endl;
            }
        }
    } catch (exception &e) {
        CERR << "mkvirt error: " << e.what() << endl;
        return 1;
    }
    return 0;
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:

