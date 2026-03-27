all:
	mkdir -p build && cd build && cmake .. && make
	cp build/server/myteams_server .
	cp build/client/myteams_cli .

clean:
	rm -rf build

fclean: clean
	rm -f myteams_server myteams_cli

re: fclean all

.PHONY: all clean fclean re