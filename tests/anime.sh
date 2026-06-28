cat > tests/anime.sh << 'EOF'
echo naruto
echo bleach | tr a-z A-Z
echo onepiece > op.txt
cat < op.txt
echo demon slayer | sed s/slayer/king/
ls | grep '\.c$'
and echo jujutsu kaisen
or echo chainsawman
EOF
