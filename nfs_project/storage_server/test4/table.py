from PyQt5.QtCore import *
from PyQt5.QtGui import *
from PyQt5.QtWidgets import *
from PyQt5.uic import loadUiType

import sys
import os
import mysql.connector as con

ui,_=loadUiType('/home/ateium/SQL_PROJECT/table.ui')

class MainApp(QWidget,ui):
    def __init__(self):
        QWidget.__init__(self)
        self.setupUi(self)
        self.select_table()
        self.show_table()
        self.cb1.currentIndexChanged.connect(self.show_table)
        self.b1.clicked.connect(lambda : os.system('python /home/ateium/SQL_PROJECT/deletedb.py &'))
        self.b2.clicked.connect(lambda : os.system(f'python /home/ateium/SQL_PROJECT/save{self.cb1.currentText()}.py &'))
        self.b4.clicked.connect(lambda : os.system(f'python /home/ateium/SQL_PROJECT/update{self.cb1.currentText()}.py &'))
        self.b3.clicked.connect(self.show_table)

    def select_table(self):
        mydb = con.connect(host="localhost",user="root",password="passwd",db="AIRPORT")
        cursor = mydb.cursor()
        cursor.execute("show tables")
        result = cursor.fetchall()
        self.cb1.clear()
        if result:
            for tables in result:
                self.cb1.addItem(str(tables[0]))

    def show_table(self):
        try:
            mydb = con.connect(host="localhost",user="root", password="passwd",db="AIRPORT")
            cursor = mydb.cursor()
            tablename = self.cb1.currentText()
            cursor.execute("select * from "+ tablename +" ")
            colnames = cursor.column_names
            result = cursor.fetchall()
            r = 0
            c = 0
            for row_number, row_data in enumerate(result):
                r += 1
                c = 0
                for column_number, data in enumerate(row_data):
                    c += 1
            self.tableReport.clear()
            self.tableReport.setColumnCount(c)
            for row_number, row_data in enumerate(result):
                self.tableReport.insertRow(row_number)
                for column_number, data in enumerate(row_data):
                    self.tableReport.setItem(row_number, column_number, QTableWidgetItem(str(data)))
            self.tableReport.setHorizontalHeaderLabels(colnames)
        except con.Error as e:
            print(e)
            print('DATABASE ERROR')

def main():
    app = QApplication(sys.argv)
    window = MainApp()
    window.show()
    app.exec()

if __name__ == '__main__':
    main()