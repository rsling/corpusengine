// example.java

// Example program for the Java bindings of the Manatee API (built from
// manatee.i with SWIG -java). It opens the corpus "susanne", prints the API
// version and the corpus size, evaluates the CQL query given as the first
// argument and prints up to 15 KWIC lines; with a second argument it also
// prints the frequency distribution of "word 1 lemma 1" with that minimum
// frequency and the collocations of the hits (word, window -5..5).
//
// Usage: java example QUERY [MINFREQ]
//
// The program was written for an older version of the bindings: the package
// name (now com.sketchengine.manatee), the KWICLines constructor taking a
// Concordance, KWICLines.nextline(int) and Concordance.freq_dist are not in
// the current interface, and the library path is hard-coded.

import java.io.*;
import com.phrasebox.manatee.*;

// The example program; its static initializer loads the JNI library.
public class example {
  static {
      //System.loadLibrary("manatee");
      System.load("/home/pary/src/manatee/api/.libs/libmanatee.so");
  }

    // Prints the values of `attr` at positions max(begpos, 0) to endpos - 1,
    // separated by spaces.
    public static void browse_corp (PosAttr attr, int begpos, int endpos) {
	int pos = begpos;
	if (pos < 0) 
	    pos = 0;
	TextIterator iter = attr.textat (pos);
	while (pos < endpos) {
	    pos ++;
	    System.out.print(iter.next());
	    System.out.print(' ');
	}
	System.out.println();
    }
    
    // Returns the text segments of a KWICLines token list (the elements at
    // even indices) joined by spaces, without their classes.
    public static String strip_tags (StrVector tokens) {
	String ret="";
	for (int i=0;  i < tokens.size(); i+=2) {
	    ret += tokens.get(i);
	    ret += ' ';
	}
	return ret;
    }

  // Runs the example; see the file comment for the arguments.
  public static void main(String argv[]) {
    System.out.println(manatee.version());


    Corpus corp = new Corpus("susanne");
    PosAttr wordattr = corp.get_attr ("word");
    System.out.println(corp.size());
    
    if (argv.length == 0) {
	System.out.println ("usage: example QUERY");
	return;
    }
    Concordance conc = new Concordance();
    conc.load_from_query (corp, argv[0], 0, 0);
    System.out.println("result:" + conc.size());
    int maxline = 15;
    if (maxline > conc.size())
	maxline = conc.size();
    KWICLines kl = new KWICLines (conc, "15#", "15#", 
				  "word", "word", "s", "#", 100, false);
    for (int linenum = 0; linenum < maxline; linenum++) {
	if (! kl.nextline (linenum))
	    break;
	System.out.printf ("%s %s <%s> %s\n",kl.get_refs(), 
			   strip_tags (kl.get_left()),
			   strip_tags (kl.get_kwic()),
			   strip_tags (kl.get_right()));
	
    }
    
    if (argv.length > 1) {
	StrVector words = new StrVector();
	IntVector freqs = new IntVector();
	IntVector norms = new IntVector();
	conc.freq_dist ("word 1 lemma 1", Integer.parseInt(argv[1]), 
			words, freqs, norms);
	for (int i=0; i < words.size(); i++)
	    System.out.printf ("%s\t%d\n", words.get(i), freqs.get(i));

	System.out.println();
	CollocItems coll = new CollocItems (conc, "word", 'f', 1,1, -5, 5, 20);
	while (!coll.eos()) {
	    System.out.printf ("%s\t%d\t%d\n", coll.get_item(), coll.get_freq(), coll.get_cnt());
	    coll.next();
	}
    }
  }
}
