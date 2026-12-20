/*
 * Created by SharpDevelop.
 * User: Yusuf Ertuğrul
 * Date: 26.11.2026
 * Time: 10:24
 * 
 * To change this template use Tools | Options | Coding | Edit Standard Headers.
 */
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Windows.Forms;

namespace seriport
{
	/// <summary>
	/// Description of MainForm.
	/// </summary>
	public partial class MainForm : Form
	{
		string gelenveri;
		
		public MainForm()
		{
			//
			// The InitializeComponent() call is required for Windows Forms designer support.
			//
			InitializeComponent();
			
			//
			// TODO: Add constructor code after the InitializeComponent() call.
			//
		}
		
		void ButtonPortAcClick(object sender, EventArgs e)
		{
			if(serialPort1.IsOpen!=true){
				serialPort1.PortName = textBoxComNo.Text;
				serialPort1.BaudRate= Convert.ToInt32(textBoxBaudrate.Text);
				serialPort1.Open();
			}
		}
		
		void ButtonPortCloseClick(object sender, EventArgs e)
		{
			if(serialPort1.IsOpen==true){
				serialPort1.Close();
			}			
		}
		
		void ButtonSeridenGonderClick(object sender, EventArgs e)
		{
			//serialPort1.Write(textBoxGidecekVeri.Text);
			if (serialPort1.IsOpen)
		    {
		        // Tiva'nın satır sonunu (\n) yakalaması için WriteLine kullanıyoruz
		        //serialPort1.WriteLine("*" + textBoxGidecekVeri.Text.Trim());
		        serialPort1.WriteLine(textBoxGidecekVeri.Text.Trim());
		    }
		}
		
		void SerialPort1DataReceived(object sender, System.IO.Ports.SerialDataReceivedEventArgs e)
		{
			//gelenveri = serialPort1.ReadExisting();
			//textBoxGelenVeri.Text = gelenveri;
			gelenveri = serialPort1.ReadLine().Trim();
			this.Invoke(new EventHandler(displaytext));
		}
		
		void displaytext(object sender, EventArgs e)
		{
			//textBoxGelenVeri.Text = textBoxGelenVeri.Text + gelenveri;
			textBoxGelenVeri.Text = gelenveri;
		}
		
		
		void ButtonSaatgonderClick(object sender, EventArgs e)
		{
			//serialPort1.Write("#"+textBoxSaat.Text);
			if (serialPort1.IsOpen)
		    {
		        serialPort1.WriteLine("#" + textBoxSaat.Text.Trim());
		    }
		}
		
		
		
		void TextBoxComNoTextChanged(object sender, EventArgs e)
		{
			
		}
	}
}
