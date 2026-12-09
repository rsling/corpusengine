# Convert the Susanne corpus to a vertical file.
#
# Usage: awk -f trsusanne.awk fc/[A-N][0-9][0-9] >source
#
# Input: Susanne text files, one line per word or markup item with the
# tab-separated fields reference, status, word tag, word, lemma and parse.
# Output (stdout): vertical file with the positional attributes word, lemma,
# tag and status, in this order, and these structures:
#   doc   file (input file name without directory) and n (counts the
#         documents within a file; a <docbrk> item starts the next one);
#   p     opened at <minbrk> and <majbrk> items;
#   head  type maj or min, from <bmajhd>/<emajhd> and <bminhd>/<eminhd>;
#   font  type bold or ital, from <bbold>/<ebold> and <bital>/<eital>;
#   g     empty tag before a word that Susanne marks with a leading +
#         (written without a space after the previous word).
# Character entities in words and lemmas (<eacute>, <hyphen>, ...) become
# Latin-1 characters, given as octal escapes, or ASCII; items whose word
# field is "-" are dropped. The parse field is not used.

# Tab-separated output; no file read yet.
BEGIN {
    OFS="	"
    prevfile="<start>"
}

# First line of an input file: close the previous file's last document and
# open the first document of this file.
FILENAME != prevfile {
    if (prevfile != "<start>") {print "</doc>"}
    prevfile=FILENAME
    docnum=1
    basename=FILENAME
    sub(/.*\//, "", basename)
    print "<doc file=\"" basename "\" n=" docnum ">"
}

END {print "</doc>"}

# begin of sentence
#$6 ~ /\[S[:.[]/ {print "<s>"}


# Word attached to the previous one: print a glue tag and remove the +.
$4 ~ /^\+/ {print "<g/>";$4 = substr ($4,2)}

# Turn markup items into structure tags and print each word as a token line
# (word, lemma, tag, status).
{
    if ($4 == "<docbrk>") {
	docnum++;
	print "<doc file=\"" basename "\" n=" docnum ">";
    }
  else if ($4 ~ /<m[ai][jn]brk>/)
      print "<p>"
  else if ($4 ~ /bm[ai][jn]hd>/)
      # XXX zahazujeme cenne informace z dalsich atributu!
      print "<head type=" substr ($4,3,3) ">"
  else if ($4 ~ /em[ai][jn]hd>/)
      print "</head>"
  else if ($4 == "<bbold>" || $4 == "<bital>")
      print "<font type=" substr ($4,3,4) ">"
  else if ($4 == "<ebold>" || $4 == "<eital>")
      print "</font>"
  else if ($4 != "-") {
      gsub(/<eacute>/,"\351",$4)
      gsub(/<egrave>/,"\350",$4)
      gsub(/<iuml>/,"\357",$4)
      gsub(/<ccedil>/,"\247",$4)
      gsub(/<ouml>/,"\366",$4)
      gsub(/<ntilde>/,"\361",$4)
      gsub(/<agrave>/,"\340",$4)
      gsub(/<oelig>/,"oe",$4)
      gsub(/<auml>/,"\344",$4)

      gsub(/<hyphen>/,"-",$4) 
      gsub(/<apos>/,"'",$4)
      sub(/<dollar>/,"$",$4)
      sub(/<mdash>/,"--",$4)
      sub(/<minus>/,"-",$4)
      sub(/<deg>/,"\260",$4)
      sub(/<ldquo>/,"\"",$4)
      sub(/<rdquo>/,"\"",$4)
      sub(/<lsquo>/,"'",$4)
      sub(/<rsquo>/,"`",$4)

      gsub(/<blank>/," ",$5)
      gsub(/<hyphen>/,"-",$5) 
      gsub(/<apos>/,"'",$5)

      gsub(/<eacute>/,"\351",$5)
      gsub(/<egrave>/,"\350",$5)
      gsub(/<iuml>/,"\357",$5)
      gsub(/<ccedil>/,"\247",$5)
      gsub(/<ouml>/,"\366",$5)
      gsub(/<ntilde>/,"\361",$5)
      gsub(/<agrave>/,"\340",$5)
      gsub(/<oelig>/,"oe",$5)
      gsub(/<auml>/,"\344",$5)

      print $4,$5,$3,$2
  }
}

# end of sentence
#$6 ~ /[^:]S(:[A-Z][0-9]*)?\]/ {print "</s>"}
